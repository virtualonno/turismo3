#ifndef GT3_CORE_SYSTEM_LANGUAGE_INFO_H
#define GT3_CORE_SYSTEM_LANGUAGE_INFO_H

class LanguageInfo {
public:
    int lang;

    LanguageInfo();
    ~LanguageInfo();
    const char *getCode();
    int isEuropean();
};

extern LanguageInfo languageInfo;
void setLanguage(LanguageInfo *info, int lang);

#endif
