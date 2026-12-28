#include "pdi/pdiusb/pdiusb_internal.h"

#define MAXUSAGE 100

struct hid_data {
    u_char *start;
    u_char *end;
    u_char *p;
    struct hid_item cur;
    int usages[MAXUSAGE];
    int nusage;
    int minset;
    int multi;
    int multimax;
    int kindset;
};

static void hid_clear_local(struct hid_item *c) {
    c->usage = 0;
    c->usage_minimum = 0;
    c->usage_maximum = 0;
    c->designator_index = 0;
    c->designator_minimum = 0;
    c->designator_maximum = 0;
    c->string_index = 0;
    c->string_minimum = 0;
    c->string_maximum = 0;
    c->set_delimiter = 0;
}

struct hid_data *hid_start_parse(void *d, int len, int kindset) {
    struct hid_data *s;

    s = (struct hid_data *)pdiusb_malloc(sizeof(*s), "HID");
    memset(s, 0, sizeof(*s));
    s->start = s->p = (u_char *)d;
    s->end = (u_char *)d + len;
    s->kindset = kindset;
    return s;
}

void hid_end_parse(struct hid_data *s) {
    while (s->cur.next != NULL) {
        struct hid_item *hi = s->cur.next->next;
        pdiusb_free(s->cur.next, "HID");
        s->cur.next = hi;
    }
    pdiusb_free(s, "HID");
}

int hid_get_item(struct hid_data *s, struct hid_item *h) {
    struct hid_item *c = &s->cur;
    u_int bTag, bType, bSize;
    u_int oldpos;
    int dval;
    u_char *p;
    struct hid_item *hi;
    int i;
    struct hid_location oldloc;

    (void)oldpos;

top:
    if (s->multimax != 0) {
        if (s->multi < s->multimax) {
            c->usage = s->usages[s->multi < s->nusage - 1 ? s->multi : s->nusage - 1];
            s->multi++;
            *h = *c;
            c->loc.pos += c->loc.size;
            h->next = NULL;
            return 1;
        } else {
            c->loc.count = s->multimax;
            s->multimax = 0;
            s->nusage = 0;
            hid_clear_local(c);
        }
    }

    for (;;) {
        u_char *data;

        p = s->p;
        if (p >= s->end)
            return 0;

        bSize = *p++;
        if (bSize == 0xfe) {
            /* long item */
            bSize = *p++;
            bSize |= *p++ << 8;
            bTag = *p++;
            data = p;
            p += bSize;
            bType = 0xff;
        } else {
            /* short item */
            bTag = bSize >> 4;
            bType = (bSize >> 2) & 3;
            bSize &= 3;
            if (bSize == 3)
                bSize = 4;
            data = p;
            p += bSize;
        }
        s->p = p;

        switch (bSize) {
        case 0:
            dval = 0;
            break;
        case 1:
            dval = (signed char)*data++;
            break;
        case 2:
            dval = *data++;
            dval |= *data++ << 8;
            dval = (short)dval;
            break;
        case 4:
            dval = *data++;
            dval |= *data++ << 8;
            dval |= *data++ << 16;
            dval |= *data++ << 24;
            break;
        default:
            continue;
        }

        switch (bType) {
        case 0: /* Main */
            switch (bTag) {
            case 8: /* Input */
                if (!(s->kindset & (1 << hid_input)))
                    continue;
                c->kind = hid_input;
                c->flags = dval;
            ret:
                if (c->flags & HIO_VARIABLE) {
                    s->multimax = c->loc.count;
                    s->multi = 0;
                    c->loc.count = 1;
                    if (s->minset) {
                        for (i = c->usage_minimum; i <= c->usage_maximum; i++) {
                            s->usages[s->nusage] = i;
                            if (s->nusage < MAXUSAGE - 1)
                                s->nusage++;
                        }
                        s->minset = 0;
                    }
                    goto top;
                } else {
                    *h = *c;
                    h->next = NULL;
                    c->loc.pos += c->loc.size * c->loc.count;
                    hid_clear_local(c);
                    s->minset = 0;
                    return 1;
                }
            case 9: /* Output */
                if (!(s->kindset & (1 << hid_output)))
                    continue;
                c->kind = hid_output;
                c->flags = dval;
                goto ret;
            case 10: /* Collection */
                c->kind = hid_collection;
                c->collection = dval;
                c->collevel++;
                *h = *c;
                hid_clear_local(c);
                s->nusage = 0;
                return 1;
            case 11: /* Feature */
                if (!(s->kindset & (1 << hid_feature)))
                    continue;
                c->kind = hid_feature;
                c->flags = dval;
                goto ret;
            case 12: /* End collection */
                c->kind = hid_endcollection;
                c->collevel--;
                *h = *c;
                hid_clear_local(c);
                s->nusage = 0;
                return 1;
            default:
                break;
            }
            break;

        case 1: /* Global */
            switch (bTag) {
            case 0:
                c->_usage_page = dval << 16;
                break;
            case 1:
                c->logical_minimum = dval;
                break;
            case 2:
                c->logical_maximum = dval;
                break;
            case 3:
                c->physical_maximum = dval;
                break;
            case 4:
                c->physical_maximum = dval;
                break;
            case 5:
                c->unit_exponent = dval;
                break;
            case 6:
                c->unit = dval;
                break;
            case 7:
                c->loc.size = dval;
                break;
            case 8:
                c->report_ID = dval;
                break;
            case 9:
                c->loc.count = dval;
                break;
            case 10: /* Push */
                hi = (struct hid_item *)pdiusb_malloc(sizeof(*hi), "HID");
                *hi = s->cur;
                c->next = hi;
                break;
            case 11: /* Pop */
                hi = c->next;
                oldloc = c->loc;
                s->cur = *hi;
                c->loc.pos = oldloc.pos;
                pdiusb_free(hi, "HID");
                break;
            default:
                break;
            }
            break;

        case 2: /* Local */
            switch (bTag) {
            case 0:
                if (bSize == 1)
                    dval = c->_usage_page | (dval & 0xff);
                else if (bSize == 2)
                    dval = c->_usage_page | (dval & 0xffff);
                c->usage = dval;
                if (s->nusage < MAXUSAGE)
                    s->usages[s->nusage++] = dval;
                break;
            case 1:
                s->minset = 1;
                if (bSize == 1)
                    dval = c->_usage_page | (dval & 0xff);
                else if (bSize == 2)
                    dval = c->_usage_page | (dval & 0xffff);
                c->usage_minimum = dval;
                break;
            case 2:
                if (bSize == 1)
                    dval = c->_usage_page | (dval & 0xff);
                else if (bSize == 2)
                    dval = c->_usage_page | (dval & 0xffff);
                c->usage_maximum = dval;
                break;
            case 3:
                c->designator_index = dval;
                break;
            case 4:
                c->designator_minimum = dval;
                break;
            case 5:
                c->designator_maximum = dval;
                break;
            case 7:
                c->string_index = dval;
                break;
            case 8:
                c->string_minimum = dval;
                break;
            case 9:
                c->string_maximum = dval;
                break;
            case 10:
                c->set_delimiter = dval;
                break;
            default:
                break;
            }
            break;

        default:
            break;
        }
    }
}

int hid_report_size(void *buf, int len, enum hid_kind k, u_char *idp) {
    struct hid_data *d;
    struct hid_item h;
    int size, id;

    id = 0;
    for (d = hid_start_parse(buf, len, 1 << k); hid_get_item(d, &h); ) {
        if (h.report_ID != 0)
            id = h.report_ID;
    }
    hid_end_parse(d);
    size = h.loc.pos;
    if (id != 0) {
        size += 8;
        *idp = id;
    } else {
        *idp = 0;
    }
    return (size + 7) / 8;
}

int hid_locate(void *desc, int size, u_int u, enum hid_kind k,
               struct hid_location *loc, u_int *flags) {
    struct hid_data *d;
    struct hid_item h;

    for (d = hid_start_parse(desc, size, 1 << k); hid_get_item(d, &h); ) {
        if (h.kind == k && !(h.flags & HIO_CONST) && h.usage == u) {
            if (loc != NULL)
                *loc = h.loc;
            if (flags != NULL)
                *flags = h.flags;
            hid_end_parse(d);
            return 1;
        }
    }
    hid_end_parse(d);
    loc->size = 0;
    return 0;
}

u_long hid_get_data(u_char *buf, struct hid_location *loc) {
    u_int hpos = loc->pos;
    u_int hsize = loc->size;
    u_int data;
    int i, s;

    if (hsize == 0)
        return 0;

    data = 0;
    s = hpos / 8;
    for (i = hpos; i < hpos + hsize; i += 8)
        data |= buf[i / 8] << ((i / 8 - s) * 8);
    data >>= hpos % 8;
    data &= (1 << hsize) - 1;
    hsize = 32 - hsize;
    /* Sign extend */
    return ((int)data << hsize) >> hsize;
}

int hid_is_collection(void *desc, int size, u_int usage) {
    struct hid_data *hd;
    struct hid_item hi;
    int err;

    hd = hid_start_parse(desc, size, 0);
    if (hd == NULL)
        return 0;

    err = hid_get_item(hd, &hi) &&
          hi.kind == hid_collection &&
          hi.usage == usage;
    hid_end_parse(hd);
    return err;
}
