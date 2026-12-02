/* The three gettext calls libaes makes; aes_stub.c answers the message itself until the language comes (A5). */
#ifndef AESVCL_WIN_LIBINTL_H
#define AESVCL_WIN_LIBINTL_H
char *bindtextdomain(const char *domain, const char *dir);
char *bind_textdomain_codeset(const char *domain, const char *codeset);
char *dgettext(const char *domain, const char *msgid);
#endif
