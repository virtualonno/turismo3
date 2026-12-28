#include "iop/pdi1394.h"

typedef struct Pdi1394NodeHistory {
    u_int flags;
    int id;
    Pdi1394Eui64 eui64;
} Pdi1394NodeHistory;

static Pdi1394Node s_nodes[PDI1394_MAX_NODES];
static Pdi1394NodeHistory s_history[PDI1394_MAX_NODES];

int pdi1394_unit_add(void) {
    u_int dir[3];
    int ret;

    dir[0] = 0x00020000;
    dir[1] = 0x12000000 | PDI1394_UNIT_SPEC_ID;
    dir[2] = 0x13000000 | PDI1394_UNIT_SW_VER;

    ret = sce1394UnitAdd(3, dir);
    if (pdi1394_ilink_err(ret) || ret <= 0) {
        return 1;
    }
    return 0;
}

void pdi1394_node_init(Pdi1394 *ctx, Pdi1394Eui64 *local_eui) {
    int i;

    for (i = 0; i < PDI1394_MAX_NODES; i++) {
        s_nodes[i].id = -1;
    }
    ctx->local_node = pdi1394_node_add(ctx, local_eui);
}

int pdi1394_node_scan(Pdi1394 *ctx, int gen) {
    Pdi1394Node *local = ctx->local_node;
    Pdi1394Node *node;
    Pdi1394Node *next;
    Pdi1394Eui64 eui;
    int count;
    int i;
    int node_id;
    int unit_id;

    if (pdi1394_ilink_err(sce1394CrGenNumber())) {
        return 1;
    }
    count = sce1394SbNodeCount();
    if (pdi1394_ilink_err(count)) {
        return 1;
    }
    ctx->bus_node_count = count;

    node_id = sce1394SbNodeId();
    if (pdi1394_ilink_err(node_id)) {
        return 1;
    }
    if (local->node_id != node_id) {
        local->node_id = node_id;
    }
    if (pdi1394_node_update(ctx, local, node_id, gen)) {
        return 1;
    }

    ctx->pdi_node_count = 0;
    for (i = 0; i < count; i++) {
        node_id = sce1394CrFindUnit(i, PDI1394_UNIT_SPEC_ID,
                                    PDI1394_UNIT_SW_VER, &unit_id);
        if (pdi1394_ilink_err(node_id)) {
            continue;
        }
        if (ctx->pdi_node_count >= PDI1394_MAX_NODES) {
            pdi1394_ee_event_post(ctx, PDI1394_EE_CMD_ERROR);
            return 1;
        }
        do {
            sce1394CrEui64(node_id, &eui);
        } while (!pdi1394_eui64_valid(&eui));

        node = pdi1394_node_find_eui64(ctx, &eui);
        if (node == NULL) {
            node = pdi1394_node_add(ctx, &eui);
        }
        if (pdi1394_node_update(ctx, node, node_id, gen)) {
            return 1;
        }
        ctx->pdi_node_count++;
    }

    for (node = TAILQ_FIRST(&ctx->nodes); node != NULL; node = next) {
        next = TAILQ_NEXT(node, link);
        if (node->gen != gen) {
            TAILQ_REMOVE(&ctx->nodes, node, link);
            pdi1394_node_remove(ctx, node);
        }
    }

    return 0;
}

Pdi1394Node *pdi1394_node_find_eui64(Pdi1394 *ctx, Pdi1394Eui64 *eui) {
    Pdi1394Node *node;

    for (node = TAILQ_FIRST(&ctx->nodes); node != NULL;
         node = TAILQ_NEXT(node, link)) {
        if (pdi1394_eui64_equal(eui, &node->eui64)) {
            return node;
        }
    }
    return NULL;
}

void pdi1394_node_set_member(Pdi1394 *ctx, int id) {
    Pdi1394Node *node;

    for (node = TAILQ_FIRST(&ctx->nodes); node != NULL;
         node = TAILQ_NEXT(node, link)) {
        if (node->id == id) {
            pdi1394_history_set_member(&node->eui64);
            node->member = 1;
            return;
        }
    }
    printf("[ERROR] where did transaction member go?\n");
}

int pdi1394_eui64_valid(const Pdi1394Eui64 *eui) {
    int i;

    for (i = 0; i < 8; i++) {
        if (eui->bytes[i] != 0) {
            break;
        }
    }
    return i != 8;
}

int pdi1394_eui64_equal(const Pdi1394Eui64 *a, const Pdi1394Eui64 *b) {
    int i;

    for (i = 0; i < 8; i++) {
        if (a->bytes[i] != b->bytes[i]) {
            return 0;
        }
    }
    return 1;
}

int pdi1394_history_all_members_present(void) {
    Pdi1394NodeHistory *p;
    int i;

    for (p = s_history, i = 0; i < PDI1394_MAX_NODES; i++, p++) {
        if ((p->flags & 3) == 2) {
            return 0;
        }
    }
    return 1;
}

void pdi1394_history_register(const Pdi1394Eui64 *eui, int id) {
    Pdi1394NodeHistory *p;
    int i;

    for (i = 0, p = s_history; i < PDI1394_MAX_NODES; i++, p++) {
        if (pdi1394_eui64_equal(eui, &p->eui64)) {
            p->flags |= 1;
            return;
        }
    }
    for (i = 0, p = s_history; i < PDI1394_MAX_NODES; i++, p++) {
        if ((p->flags & 1) == 0) {
            p->eui64 = *eui;
            p->id = id;
            p->flags |= 1;
            return;
        }
    }
}

int pdi1394_history_lookup_free_id(const Pdi1394Eui64 *eui) {
    Pdi1394NodeHistory *p;
    int i;

    for (p = s_history, i = 0; i < PDI1394_MAX_NODES; i++, p++) {
        if (pdi1394_eui64_equal(&p->eui64, eui) && (p->flags & 1) == 0) {
            return p->id;
        }
    }
    return -1;
}

void pdi1394_history_clear_members(void) {
    Pdi1394NodeHistory *p;
    int i;

    for (p = s_history, i = 0; i < PDI1394_MAX_NODES; i++, p++) {
        p->flags &= ~2;
    }
}

void pdi1394_history_set_member(const Pdi1394Eui64 *eui) {
    Pdi1394NodeHistory *p;
    int i;

    for (p = s_history, i = 0; i < PDI1394_MAX_NODES; i++, p++) {
        if (pdi1394_eui64_equal(&p->eui64, eui)) {
            p->flags |= 2;
        }
    }
}

int pdi1394_history_is_member(const Pdi1394Eui64 *eui) {
    Pdi1394NodeHistory *p;
    int i;

    for (p = s_history, i = 0; i < PDI1394_MAX_NODES; i++, p++) {
        if (pdi1394_eui64_equal(&p->eui64, eui) && (p->flags & 2)) {
            return 1;
        }
    }
    return 0;
}

void pdi1394_history_mark_absent(const Pdi1394Eui64 *eui) {
    Pdi1394NodeHistory *p;
    int i;

    for (p = s_history, i = 0; i < PDI1394_MAX_NODES; i++, p++) {
        if (pdi1394_eui64_equal(&p->eui64, eui)) {
            p->flags &= ~1;
        }
    }
}

Pdi1394Node *pdi1394_node_find_id(Pdi1394 *ctx, int node_id) {
    Pdi1394Node *node;

    for (node = TAILQ_FIRST(&ctx->nodes); node != NULL;
         node = TAILQ_NEXT(node, link)) {
        if (node->node_id == node_id) {
            return node;
        }
    }
    return NULL;
}

Pdi1394Node *pdi1394_node_add(Pdi1394 *ctx, Pdi1394Eui64 *eui) {
    static const struct SemaParam sema_param = { 0, 0, 1, 1 };
    Pdi1394Node *node;
    Pdi1394Node *it;
    int i;
    int slot;

    node = pdi1394_node_find_eui64(ctx, eui);
    if (node != NULL) {
        return node;
    }

    for (i = 0; i < PDI1394_MAX_NODES; i++) {
        if (s_nodes[i].id == -1) {
            node = &s_nodes[i];
            goto found;
        }
    }
    return NULL;

found:
    memset(node, 0, sizeof(*node));
    node->sema = CreateSema((struct SemaParam *)&sema_param);
    node->eui64 = *eui;

    slot = pdi1394_history_lookup_free_id(eui);
    if (slot == -1) {
        slot = 0;
    retry:
        for (it = TAILQ_FIRST(&ctx->nodes); it != NULL;
             it = TAILQ_NEXT(it, link)) {
            if (it->id == slot) {
                slot++;
                goto retry;
            }
        }
    }

    node->member = pdi1394_history_is_member(eui);
    node->id = slot;
    node->ring = pdi1394_ring_alloc(slot);
    TAILQ_INSERT_TAIL(&ctx->nodes, node, link);
    ctx->node_mask |= (1 << slot);
    pdi1394_history_register(eui, slot);
    return node;
}

void pdi1394_node_remove(Pdi1394 *ctx, Pdi1394Node *node) {
    ctx->node_mask &= ~(1 << node->id);
    pdi1394_ring_free(node->ring);
    if (node->tr) {
        sce1394TrFree(node->tr);
    }
    pdi1394_history_mark_absent(&node->eui64);
    DeleteSema(node->sema);
    memset(node, 0, sizeof(*node));
    node->id = -1;
}

int pdi1394_node_update(Pdi1394 *ctx, Pdi1394Node *node, int node_id, int gen) {
    static int s_fail_count;
    int tr;

    node->gen = gen;
    node->node_id = node_id;

    if (!node->tr) {
        if (pdi1394_ilink_err(node->tr = sce1394TrAlloc(node_id, 0))) {
            node->id = -1;
            goto fail;
        }
    }

    tr = node->tr;
    if (!pdi1394_ilink_err(sce1394TrSet(tr, SCE1394_TR_GENERATION, gen)) &&
        !pdi1394_ilink_err(sce1394TrSet(tr, SCE1394_TR_NODE_ID, node_id)) &&
        !pdi1394_ilink_err(
            sce1394TrSet(tr, SCE1394_TR_SPEED, SCE1394_SPEED_S400))) {
        return 0;
    }

    if (s_fail_count++ > 1000) {
        printf("%s: failed.\n", "pdi1394_node_update");
        s_fail_count = 0;
    }
    DelayThread(1000);
fail:
    return 1;
}

int pdi1394_node_write(Pdi1394Node *node, void *buf, int size, u_int addr_lo) {
    int retry = 8;
    int tr = node->tr;
    int err;
    int rcode;

    do {
        err = sce1394TrWrite(tr, 0, addr_lo, size, buf);
        if (err > 0) {
            err = 0;
        }
        sce1394TrGet(tr, SCE1394_TR_RCODE, &rcode);
        if (err == SCE1394_ERR_BUS_RESET) {
            return SCE1394_ERR_BUS_RESET;
        }
        if (err == 0 && rcode == 0) {
            break;
        }
    } while (retry-- > 0);

    if (rcode != 0) {
        return SCE1394_ERR_TIMEOUT;
    }
    return 0;
}
