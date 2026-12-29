// HEX SDK

#include <string>

#include <hex/cli_module.h>
#include <hex/cli_support_helper.h>
#include <hex/test.h>

// CliSupportHelper::select with a one-liner argument: the name of an entry selects that
// entry, a number is the 1-based index that "list" prints, and anything else is refused.
// Before, the argument went through atoi(): a name became 0 and selected the first entry.

static const char *LIST = "printf 'a.meta\\nb.meta\\n3\\n'";

static bool Select(const char *arg, std::string *value)
{
    const char *argv[] = { "delete", arg };
    value->clear();
    return CliSupportHelper::select(LIST, 2, argv, 1, value);
}

int main()
{
    std::string v;

    // by name
    HEX_TEST(Select("a.meta", &v) && v == "a.meta");
    HEX_TEST(Select("b.meta", &v) && v == "b.meta");

    // by the index that "list" prints
    HEX_TEST(Select("1", &v) && v == "a.meta");
    HEX_TEST(Select("2", &v) && v == "b.meta");

    // an entry whose name is a number wins over the index
    HEX_TEST(Select("3", &v) && v == "3");

    // refused, and nothing is selected
    const char *bad[] = { "", "0", "4", "-1", "abc", "1x", "a.met", "a.meta ", "/var/support/a.meta", "99999999999999999999" };
    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i)
        HEX_TEST_STR(!Select(bad[i], &v) && v.empty(), bad[i]);

    // empty list
    const char *argv[] = { "delete", "1" };
    HEX_TEST(!CliSupportHelper::select("true", 2, argv, 1, &v));

    return HexTestResult;
}
