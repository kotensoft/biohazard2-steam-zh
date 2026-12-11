#ifndef RE2_WINDOWS_SAVE_NAME_H
#define RE2_WINDOWS_SAVE_NAME_H

/* Observed on Windows: the engine appends ASCII "_2" to a CP932 stem.
 * A numeric collision suffix may be displayed; leave all filename bytes alone.
 * Unknown or mixed encodings still use the normal engine drawing path. */
typedef struct {
    unsigned stem, digits;
} Re2SaveNameSuffix;

static Re2SaveNameSuffix re2_save_name_suffix(const unsigned char *s, unsigned n) {
    Re2SaveNameSuffix none = {n, 0};
    if (!s || n < 16 || n > 70) return none;
    unsigned mark = n;
    while (mark && s[mark-1] >= '0' && s[mark-1] <= '9') --mark;
    unsigned digits = n-mark;
    if (!digits || digits > 3 || mark < 15 || s[mark-1] != '_' || s[mark] == '0' ||
        (digits == 1 && s[mark] == '1') || (mark-1)%2) return none;
    return (Re2SaveNameSuffix){mark-1, digits};
}
#endif
