// Logo names by car maker, and by maker or tuner.
struct MakerLogoStringPool {
    char alfaromeo[16];
    char astonmartin[16];
    char chevrolet[16];
    char chrysler[16];
    char daihatsu[16];
    char infiniti[16];
    char mercedes[16];
    char mitsubishi[16];
    char polyphony[16];
    char tickford[16];
    char tommykaira[16];
    char vauxhall[16];
    char volkswagen[16];
};

extern const MakerLogoStringPool makerLogoStrings;

const char *makerLogoNames[46] = {
    "acura", makerLogoStrings.alfaromeo, makerLogoStrings.astonmartin, "audi", "bmw",
    makerLogoStrings.chevrolet, makerLogoStrings.chrysler, "citroen", makerLogoStrings.daihatsu,
    "dodge", "fiat", "ford", "gillet", "honda", makerLogoStrings.infiniti, "jaguar", "lancia",
    "lexus", "lister", "lotus", "mazda", makerLogoStrings.mercedes, "mercury", "mg_mini",
    makerLogoStrings.mitsubishi, "nissan", "opel", "pagani", "panoz", "peugeot", "plymoth",
    makerLogoStrings.polyphony, "renault", "rover", "ruf", "shelby", "subaru", "suzuki",
    makerLogoStrings.tickford, makerLogoStrings.tommykaira, "toyota", "tvr",
    makerLogoStrings.vauxhall, "vector", "venturi", makerLogoStrings.volkswagen,
};
const char *tunerLogoNames[52] = {
    "acura", makerLogoStrings.alfaromeo, makerLogoStrings.astonmartin, "audi", "bmw",
    makerLogoStrings.chevrolet, makerLogoStrings.chrysler, "citroen", makerLogoStrings.daihatsu,
    "dodge", "fiat", "ford", "gillet", "honda", makerLogoStrings.infiniti, "jaguar", "lancia",
    "lexus", "lister", "lotus", "mazda", makerLogoStrings.mercedes, "mercury", "mg_mini", "mines",
    makerLogoStrings.mitsubishi, "mugen", "nismo", "nissan", "opel", "pagani", "panoz", "peugeot",
    "plymoth", makerLogoStrings.polyphony, "renault", "rover", "ruf", "shelby", "spoon", "subaru",
    "suzuki", makerLogoStrings.tickford, makerLogoStrings.tommykaira, "toms", "toyota", "trd",
    "tvr", makerLogoStrings.vauxhall, "vector", "venturi", makerLogoStrings.volkswagen,
};

extern const MakerLogoStringPool makerLogoStrings __attribute__((aligned(8))) = {
    "alfaromeo",
    "astonmartin",
    "chevrolet",
    "chrysler",
    "daihatsu",
    "infiniti",
    "mercedes",
    "mitsubishi",
    "polyphony",
    "tickford",
    "tommykaira",
    "vauxhall",
    "volkswagen",
};
