#include <assert.h>
#include <string.h>
#include "../runtime/windows-save-name.h"

static void check(const char *s, unsigned stem, unsigned digits) {
    Re2SaveNameSuffix a = re2_save_name_suffix((const unsigned char *)s, (unsigned)strlen(s));
    assert(stem == a.stem && digits == a.digits);
}
int main(void) {
    const char base[] = "123456789012345678901234567890ab";
    assert(strlen(base) == 32);
    check(base,32,0);
    check("123456789012345678901234567890ab_2",32,1);
    check("123456789012345678901234567890ab_10",32,2);
    check("123456789012345678901234567890ab_999",32,3);
    check("123456789012345678901234567890ab_1",34,0);
    check("123456789012345678901234567890ab_00",35,0);
    check("123456789012345678901234567890ab_9999",37,0);
    check("123456789012345678901234567890abc_2",35,0);
    assert(re2_save_name_suffix(0,34).stem==34);
}
