// HEX SDK

#include <stdio.h>
#include <string>

#include <hex/cli_util.h>
#include <hex/test.h>

// CliVPrintfEx formats into a 512-byte stack buffer and, when the text does not fit,
// formats it again into a heap buffer. The second pass must not reuse the va_list that
// the first pass consumed: when it did, a long help text came out as its last few lines.
// Each case prints to stdout, redirected to a file, and compares the file with the text.

#define OUTPUT "output"

static void Redirect()
{
    fflush(stdout);
    if (freopen(OUTPUT, "w", stdout) == NULL) {
        perror("freopen " OUTPUT);
        exit(2);
    }
}

static std::string Captured()
{
    fflush(stdout);
    std::string s;
    FILE *f = fopen(OUTPUT, "r");
    if (f != NULL) {
        char buf[4096];
        size_t n;
        while ((n = fread(buf, 1, sizeof(buf), f)) > 0)
            s.append(buf, n);
        fclose(f);
    }
    return s;
}

// len characters in lines of 39 characters plus '\n', each line a different letter:
// no line wraps at 80 columns, and a missing or shifted part shows up.
static std::string Text(size_t len)
{
    std::string s;
    for (size_t i = 0; s.size() < len; ++i) {
        s.append(39, (char)('a' + i % 26));
        s.push_back('\n');
    }
    s.resize(len);
    return s;
}

// CliPrintf ends the output with a newline when the text does not end with one.
static std::string Expected(const std::string &text)
{
    if (!text.empty() && text[text.size() - 1] == '\n')
        return text;
    return text + "\n";
}

static size_t FirstDiff(const std::string &a, const std::string &b)
{
    size_t i = 0;
    while (i < a.size() && i < b.size() && a[i] == b[i])
        ++i;
    return i;
}

static void Check(const char *name, const std::string &text)
{
    std::string got = Captured();
    std::string want = Expected(text);
    if (got != want) {
        fprintf(stderr, "%s: printed %zu bytes, expected %zu, first difference at byte %zu\n",
                name, got.size(), want.size(), FirstDiff(got, want));
    }
    HEX_TEST_STR(got == want, name);
}

int main()
{
    // 511 bytes fit the stack buffer with its terminator; 512 and more take the heap pass.
    const size_t sizes[] = { 100, 511, 512, 513, 2000 };
    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); ++i) {
        std::string t = Text(sizes[i]);
        char name[80];
        snprintf(name, sizeof(name), "CliPrintf(\"%%s\") prints a %zu-byte text unchanged", sizes[i]);
        Redirect();
        CliPrintf("%s", t.c_str());
        Check(name, t);
    }

    // Three arguments, over 512 bytes in all, as in the help line "Usage: %s".
    std::string a = Text(300);
    std::string b = Text(300);
    Redirect();
    CliPrintf("Usage: %s %d %s", a.c_str(), 42, b.c_str());
    Check("CliPrintf with three arguments over 512 bytes prints each argument in order",
          "Usage: " + a + " 42 " + b);

    return HexTestResult;
}
