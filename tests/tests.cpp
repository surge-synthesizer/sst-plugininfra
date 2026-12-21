/*
 * sst-plugininfra - an open source library of plugin infrastructure
 * built by Surge Synth Team.
 *
 * Copyright 2018-2025, various authors, as described in the GitHub
 * transaction log.
 *
 * sst-plugininfra is released under the MIT License. It has subordinate
 * libraries with licenses as described in libs/
 *
 * All source in sst-plugininfra available at
 * https://github.com/surge-synthesizer/sst-plugininfra
 */
#define CATCH_CONFIG_RUNNER
#include "catch2/catch2.hpp"

#include <cstring>
#include <iostream>
#include <string>
#include <fstream>
#include <memory>
#include <vector>

#include <sst/plugininfra.h>
#include <sst/plugininfra/userdefaults.h>
#include <sst/plugininfra/strnatcmp.h>
#include "sst/plugininfra/keybindings.h"
#include "filesystem/import.h"
#include "tinyxml/tinyxml.h"

TEST_CASE("FileSystem")
{
    SECTION("Can make a path")
    {
        auto p = fs::path{"tmp"} / fs::path{"var"};
        auto s = p.u8string();
        s[3] = ' ';
        REQUIRE(s == "tmp var");
    }
}

TEST_CASE("Paths Tests")
{
    SECTION("Got a documents folder")
    {
        auto dpath = sst::plugininfra::paths::bestDocumentsFolderPathFor("surge-test");
        std::cout << dpath.u8string() << std::endl;

        INFO("document path is " << dpath.u8string());
        REQUIRE(!dpath.empty());

        REQUIRE((dpath.filename().u8string() == "surge-test" ||
                 dpath.filename().u8string() == ".surge-test"));
        REQUIRE(!dpath.parent_path().empty());
        REQUIRE(!dpath.parent_path().filename().empty());
    }

    SECTION("Got a documents with Vendor folder")
    {
        auto dpath =
            sst::plugininfra::paths::bestDocumentsVendorFolderPathFor("my-vendor", "surge-test");
        std::cout << dpath.u8string() << std::endl;

        INFO("document path is " << dpath.u8string());
        REQUIRE(!dpath.empty());
        REQUIRE(dpath.filename().u8string() == "surge-test");
        dpath = dpath.parent_path();
        REQUIRE(!dpath.empty());
        REQUIRE((dpath.filename().u8string() == "my-vendor" ||
                 dpath.filename().u8string() == ".my-vendor"));
        REQUIRE(!dpath.parent_path().empty());
        REQUIRE(!dpath.parent_path().filename().empty());
    }

    SECTION("Got a library folder")
    {
        auto dpath = sst::plugininfra::paths::bestLibrarySharedFolderPathFor("surge-test");
        std::cout << dpath.u8string() << std::endl;

        INFO("library path is " << dpath.u8string());
        REQUIRE(!dpath.empty());
        REQUIRE(dpath.filename().u8string() == "surge-test");
        REQUIRE(!dpath.parent_path().empty());
        REQUIRE(!dpath.parent_path().filename().empty());
    }

    SECTION("Got a library with Vendor folder")
    {
        auto dpath = sst::plugininfra::paths::bestLibrarySharedVendorFolderPathFor("my-vendor",
                                                                                   "surge-test");
        std::cout << dpath.u8string() << std::endl;
        INFO("library path is " << dpath.u8string());
        REQUIRE(!dpath.empty());
        REQUIRE(dpath.filename().u8string() == "surge-test");
        dpath = dpath.parent_path();
        REQUIRE(!dpath.empty());
        REQUIRE(dpath.filename().u8string() == "my-vendor");
        REQUIRE(!dpath.parent_path().empty());
        REQUIRE(!dpath.parent_path().filename().empty());
    }

    SECTION("Got a user library folder")
    {
        auto dpath = sst::plugininfra::paths::bestLibrarySharedFolderPathFor("surge-test", true);
        std::cout << dpath.u8string() << std::endl;

        INFO("library path is " << dpath.u8string());
        REQUIRE(!dpath.empty());
        REQUIRE(dpath.filename().u8string() == "surge-test");
        REQUIRE(!dpath.parent_path().empty());
        REQUIRE(!dpath.parent_path().filename().empty());
    }

    SECTION("Got a user library with Vendor folder")
    {
        auto dpath = sst::plugininfra::paths::bestLibrarySharedVendorFolderPathFor(
            "my-vendor", "surge-test", true);
        std::cout << dpath.u8string() << std::endl;
        INFO("library path is " << dpath.u8string());
        REQUIRE(!dpath.empty());
        REQUIRE(dpath.filename().u8string() == "surge-test");
        dpath = dpath.parent_path();
        REQUIRE(!dpath.empty());
        REQUIRE(dpath.filename().u8string() == "my-vendor");
        REQUIRE(!dpath.parent_path().empty());
        REQUIRE(!dpath.parent_path().filename().empty());
    }
}

TEST_CASE("FTZ", "[dsp]")
{
    auto g = sst::plugininfra::cpufeatures::FPUStateGuard();

    unsigned char min_float[4] = {0x00, 0x00, 0x80, 0x00};
    float f_min;
    memcpy(&f_min, min_float, 4);
    REQUIRE(f_min != 0.f);

    unsigned char res_float[4];
    for (int i = 0; i < 100; ++i)
    {
        // don't let the compiler optimize me away!
        auto r = 1.0 / (fabs(rand() % 10) + 1.1); // a number < 1
        float ftz_float = f_min * r;
        memcpy(res_float, &ftz_float, 4);
        for (int i = 0; i < 4; ++i)
        {
            REQUIRE(res_float[i] == 0);
        }
        REQUIRE(ftz_float == 0.f);
    }
}

TEST_CASE("Defaults")
{
    enum K
    {
        Foo,
        Bar,
        Three,
        Four,
        nK
    };
    auto k2s = [](K k) -> std::string {
        if (k == Foo)
            return "Foo";
        if (k == Bar)
            return "Bar";
        if (k == Three)
            return "Three";
        if (k == Four)
            return "Four";
        return "Blugh";
    };
    using P = sst::plugininfra::defaults::Provider<K, nK>;

    SECTION("Write and Read")
    {
        int di = 0;
        auto td = fs::temp_directory_path() / ("tst_" + std::to_string(di));
        while (fs::exists(td) && di < 1000)
        {
            di++;
            td = fs::temp_directory_path() / ("tst_" + std::to_string(di));
        }
        REQUIRE(di < 1000);
        fs::create_directories(td);
        INFO("Making test in " << td.u8string());
        auto p1 = P(td, "TestCase", k2s, [](auto a, auto b) {});
        REQUIRE(p1.getUserDefaultValue(Foo, 1) == 1);
        REQUIRE(p1.getUserDefaultValue(Bar, "bb") == "bb");
        REQUIRE(p1.getUserDefaultValue(Three, std::pair{2, 2}) == std::pair{2, 2});
        REQUIRE(p1.getUserDefaultPath(Four, td) == td);

        p1.updateUserDefaultValue(Foo, 2);
        p1.updateUserDefaultValue(Bar, "qq");
        p1.updateUserDefaultValue(Three, std::pair{7, 9});
        auto nd = td / ("chg" + std::to_string(rand()));
        p1.updateUserDefaultPath(Four, nd);

        REQUIRE(p1.getUserDefaultValue(Foo, 1) == 2);
        REQUIRE(p1.getUserDefaultValue(Bar, "bb") == "qq");
        REQUIRE(p1.getUserDefaultValue(Three, std::pair{2, 2}) == std::pair{7, 9});
        REQUIRE(p1.getUserDefaultPath(Four, td) == nd);
    }

    SECTION("Write and Read Cross Instances")
    {
        int di = 0;
        auto td = fs::temp_directory_path() / ("tst_" + std::to_string(di));
        while (fs::exists(td) && di < 1000)
        {
            di++;
            td = fs::temp_directory_path() / ("tst_" + std::to_string(di));
        }
        auto nd = td / ("chg" + std::to_string(rand()));

        REQUIRE(di < 1000);
        fs::create_directories(td);
        INFO("Making test in " << td.u8string());
        {
            auto p1 = P(td, "TestCase", k2s, [](auto a, auto b) {});
            REQUIRE(p1.getUserDefaultValue(Foo, 1) == 1);
            REQUIRE(p1.getUserDefaultValue(Bar, "bb") == "bb");
            REQUIRE(p1.getUserDefaultValue(Three, std::pair{2, 2}) == std::pair{2, 2});
            REQUIRE(p1.getUserDefaultPath(Four, td) == td);

            p1.updateUserDefaultValue(Foo, 2);
            p1.updateUserDefaultValue(Bar, "qq");
            p1.updateUserDefaultValue(Three, std::pair{7, 9});
            p1.updateUserDefaultPath(Four, nd);

            REQUIRE(p1.getUserDefaultValue(Foo, 1) == 2);
            REQUIRE(p1.getUserDefaultValue(Bar, "bb") == "qq");
            REQUIRE(p1.getUserDefaultValue(Three, std::pair{2, 2}) == std::pair{7, 9});
            REQUIRE(p1.getUserDefaultPath(Four, td) == nd);
        }

        auto p2 = P(td, "TestCase", k2s, [](auto a, auto b) {});
        REQUIRE(p2.getUserDefaultValue(Foo, 1) == 2);
        REQUIRE(p2.getUserDefaultValue(Bar, "bb") == "qq");
        REQUIRE(p2.getUserDefaultValue(Three, std::pair{2, 2}) == std::pair{7, 9});
        REQUIRE(p2.getUserDefaultPath(Four, td) == nd);
    }
}

TEST_CASE("Malformed defaults file is ignored rather than trusted")
{
    // The defaults file sits in a user directory and is plain XML, so it turns up
    // hand edited, truncated by a half finished write, or written by a build with
    // different ideas. TiXmlElement::Attribute returns null for anything absent,
    // and the reader took every attribute on faith: a defaults element with no
    // version attribute reached strcmp(nullptr, "1"), a default with no key or
    // value built a std::string from nullptr, and a missing type left the int that
    // Attribute(name, int*) never wrote to be cast into a ValueType.
    enum K
    {
        Foo,
        Bar,
        Three,
        nK
    };
    auto k2s = [](K k) -> std::string {
        if (k == Foo)
            return "Foo";
        if (k == Bar)
            return "Bar";
        if (k == Three)
            return "Three";
        return "Blugh";
    };
    using P = sst::plugininfra::defaults::Provider<K, nK>;

    auto withDefaultsFile = [](const std::string &xml) {
        int di = 0;
        auto td = fs::temp_directory_path() / ("udmal_" + std::to_string(di));
        while (fs::exists(td) && di < 1000)
        {
            di++;
            td = fs::temp_directory_path() / ("udmal_" + std::to_string(di));
        }
        REQUIRE(di < 1000);
        fs::create_directories(td);
        std::ofstream ofs(td / "TestCaseUserDefaults.xml");
        ofs << xml;
        ofs.close();
        return td;
    };

    auto swallowErrors = [](auto a, auto b) {};

    // Each of these used to take the reader through a null pointer or an
    // uninitialised read on construction, so reaching the assertion at all is
    // most of what is being checked here.
    struct Case
    {
        const char *what;
        const char *xml;
    };
    std::vector<Case> cases{
        {"no version attribute", R"(<defaults><default key="Foo" type="2" value="3"/></defaults>)"},
        {"no key attribute", R"(<defaults version="1"><default type="2" value="3"/></defaults>)"},
        {"no type attribute", R"(<defaults version="1"><default key="Foo" value="3"/></defaults>)"},
        {"no value attribute", R"(<defaults version="1"><default key="Foo" type="2"/></defaults>)"},
        {"type that is not a number",
         R"(<defaults version="1"><default key="Foo" type="banana" value="3"/></defaults>)"},
        {"int value that is not a number",
         R"(<defaults version="1"><default key="Foo" type="2" value="banana"/></defaults>)"},
        {"int value too large for int",
         R"(<defaults version="1"><default key="Foo" type="2" value="99999999999"/></defaults>)"},
        {"pair missing its second value",
         R"(<defaults version="1"><default key="Three" type="3" firstvalue="1"/></defaults>)"},
    };

    for (const auto &c : cases)
    {
        DYNAMIC_SECTION("survives " << c.what)
        {
            auto td = withDefaultsFile(c.xml);
            std::unique_ptr<P> p;
            REQUIRE_NOTHROW(p = std::make_unique<P>(td, "TestCase", k2s, swallowErrors));
            // nothing usable was in the file, so the caller's fallback stands
            REQUIRE(p->getUserDefaultValue(Foo, 7) == 7);
            REQUIRE(p->getUserDefaultValue(Three, std::pair{2, 2}) == std::pair{2, 2});
        }
    }

    SECTION("a well formed file still reads")
    {
        auto td = withDefaultsFile(
            R"(<defaults version="1"><default key="Foo" type="2" value="3"/></defaults>)");
        auto p = P(td, "TestCase", k2s, swallowErrors);
        REQUIRE(p.getUserDefaultValue(Foo, 7) == 3);
    }
}

TEST_CASE("strnatcmp with spaces", "[infra]")
{
    SECTION("Basic Compare")
    {
        REQUIRE(strnatcmp("foo", "bar") == 1);
        REQUIRE(strnatcmp("bar", "foo") == -1);
        REQUIRE(strnatcmp("bar", "bar") == 0);
    }

    SECTION("Number Compare")
    {
        REQUIRE(strnatcmp("1 foo", "2 foo") == -1);
        REQUIRE(strnatcmp("1 foo", "11 foo") == -1);
        REQUIRE(strnatcmp("1 foo", "91 foo") == -1);
        REQUIRE(strnatcmp("01 foo", "91 foo") == -1);
        REQUIRE(strnatcmp("91 foo", "1 foo") == 1);
        REQUIRE(strnatcmp("91 foo", "01 foo") == 1);
        REQUIRE(strnatcmp("91 foo", "001 foo") == 1);
        REQUIRE(strnatcmp("1 foo", "112 foo") == -1);
        REQUIRE(strnatcmp("91 foo", "112 foo") == -1);
        REQUIRE(strnatcmp("112 foo", "91 foo") == 1);
        REQUIRE(strnatcmp("01 foo", "2 foo") == -1);
        REQUIRE(strnatcmp("001 foo", "2 foo") == -1);
        REQUIRE(strnatcmp("001 foo", "002 foo") == -1);
        // Fix these one day
        // REQUIRE(strnatcmp("01 foo", "002 foo") == -1);
        // REQUIRE(strnatcmp("1 foo", "002 foo") == -1);
        // REQUIRE(strnatcmp("1 foo", "02 foo") == -1);
    }

    SECTION("Spaces vs Letters")
    {
        REQUIRE(strnatcmp("hello", "zebra") == -1);
        REQUIRE(strnatcmp("hello ", "zebra") == -1);
        REQUIRE(strnatcmp(" hello", "zebra") == -1);
        REQUIRE(strnatcmp("hello", " zebra") == -1);
        REQUIRE(strnatcmp("hello", "zebra ") == -1);
        REQUIRE(strnatcmp("hello", "z") == -1);
        REQUIRE(strnatcmp("hello", "z ") == -1);
        REQUIRE(strnatcmp("hello", " z") == -1);
        REQUIRE(strnatcmp(" hello", "z") == -1);
        REQUIRE(strnatcmp("hello ", "z") == -1);
    }

    SECTION("Central Spaces")
    {
        REQUIRE(strnatcmp("Spa Day", "SpaDay") == -1);
        REQUIRE(strnatcmp("SpaDay", "Spa Day") == 1);
    }
    SECTION("Doubled Spaces") { REQUIRE(strnatcmp("Spa  Day", "Spa Day") == 0); }
}

TEST_CASE("macOS/Windows Context Menu Case Difference")
{
    std::string t = "Mac is Doing Context Menus Like This";

    auto r = sst::plugininfra::misc_platform::toOSCase(t);

#if WINDOWS
    REQUIRE(r.compare(std::string{"Mac is doing context menus like this"}) == 0);
#else
    REQUIRE(r.compare(t) == 0);
#endif
}

TEST_CASE("Generates a backtrace")
{
    // There's really no test for this other than it links
    auto r = sst::plugininfra::misc_platform::stackTraceToString();
    std::cout << r << std::endl;
    REQUIRE(!r.empty());
}

TEST_CASE("Dark Mode Returns Something")
{
    bool dm = sst::plugininfra::misc_platform::isDarkMode();
    std::cout << "DARK MODE IS " << dm << std::endl;
    REQUIRE(true);
}

TEST_CASE("Keybindings Compile Absent JUCE")
{
    enum Foo
    {
        FIRST,
        SECOND,
        THIRD
    };
    struct TestKeyPress
    {
        struct M
        {
            bool isCtrlDown() const { return false; }
            bool isAltDown() const { return false; }
            bool isShiftDown() const { return false; }
            bool isCommandDown() const { return false; }
        };
        M getModifiers() const { return M(); }
        char getTextCharacter() const { return ' '; }
        int getKeyCode() const { return 0; }
    };
    typedef sst::plugininfra::KeyMapManager<Foo, 3, TestKeyPress> keymap_t;
    auto km = std::make_unique<keymap_t>(
        fs::path(), "TestProduct", [](Foo f) { return ""; }, [](auto a, auto b) {});
    REQUIRE(km);

    km->addBinding(FIRST, {'S'});
    km->matches(TestKeyPress());
}

TEST_CASE("Keybindings file with a binding that has no function")
{
    // The mappings file sits in a user directory, so a binding element can turn up
    // without the attribute the reader keys on. TiXmlElement::Attribute returns
    // null for that, and stringToEnum is keyed by std::string, so the lookup builds
    // a std::string from nullptr. The textChar and keyCode reads just below it in
    // the same loop already check before use.
    enum Foo
    {
        FIRST,
        SECOND,
        THIRD
    };
    struct TestKeyPress
    {
        struct M
        {
            bool isCtrlDown() const { return false; }
            bool isAltDown() const { return false; }
            bool isShiftDown() const { return false; }
            bool isCommandDown() const { return false; }
        };
        M getModifiers() const { return M(); }
        char getTextCharacter() const { return ' '; }
        int getKeyCode() const { return 0; }
    };
    typedef sst::plugininfra::KeyMapManager<Foo, 3, TestKeyPress> keymap_t;

    auto e2s = [](Foo f) -> std::string {
        if (f == FIRST)
            return "first";
        if (f == SECOND)
            return "second";
        return "third";
    };

    int di = 0;
    auto td = fs::temp_directory_path() / ("kbtst_" + std::to_string(di));
    while (fs::exists(td) && di < 1000)
    {
        di++;
        td = fs::temp_directory_path() / ("kbtst_" + std::to_string(di));
    }
    REQUIRE(di < 1000);
    fs::create_directories(td);

    {
        std::ofstream ofs(td / "TestProductKeyboardMappings.xml");
        ofs << R"(<keymappings><binding keyCode="65"/></keymappings>)";
    }

    auto km = std::make_unique<keymap_t>(td, "TestProduct", e2s, [](auto a, auto b) {});
    REQUIRE(km);
    REQUIRE_NOTHROW(km->unstreamFromXML());
}

TEST_CASE("Keybindings Can Stream Only Changed Bindings")
{
    enum Foo
    {
        FIRST,
        SECOND
    };
    struct TestKeyPress
    {
        struct M
        {
            bool isCtrlDown() const { return false; }
            bool isAltDown() const { return false; }
            bool isShiftDown() const { return false; }
            bool isCommandDown() const { return false; }
        };
        M getModifiers() const { return M(); }
        char getTextCharacter() const { return ' '; }
        int getKeyCode() const { return 0; }
    };
    typedef sst::plugininfra::KeyMapManager<Foo, 2, TestKeyPress> keymap_t;

    auto e2s = [](Foo f) -> std::string { return f == FIRST ? "first" : "second"; };

    int di = 0;
    auto td = fs::temp_directory_path() / ("kbchg_" + std::to_string(di));
    while (fs::exists(td) && di < 1000)
    {
        di++;
        td = fs::temp_directory_path() / ("kbchg_" + std::to_string(di));
    }
    REQUIRE(di < 1000);
    fs::create_directories(td);

    {
        auto km = std::make_unique<keymap_t>(td, "TestProduct", e2s, [](auto a, auto b) {});
        km->streamDefaultBindings = false;
        km->addBinding(FIRST, {(int)'S'});
        km->addBinding(SECOND, {(int)'T'});
        km->bindings[SECOND].keyCode = 'U';
        km->streamToXML();
    }

    TiXmlDocument doc;
    REQUIRE(doc.LoadFile(td / "TestProductKeyboardMappings.xml"));
    auto el = doc.FirstChildElement("keymappings");
    REQUIRE(el);
    int count{0};
    for (auto c = el->FirstChildElement(); c; c = c->NextSiblingElement())
    {
        REQUIRE(std::string(c->Attribute("function")) == "second");
        count++;
    }
    REQUIRE(count == 1);

    // a default which changes after the file was written still applies
    auto km2 = std::make_unique<keymap_t>(td, "TestProduct", e2s, [](auto a, auto b) {});
    km2->addBinding(FIRST, {(int)'X'});
    km2->addBinding(SECOND, {(int)'T'});
    REQUIRE(km2->unstreamFromXML());
    REQUIRE(km2->bindings[FIRST].keyCode == 'X');
    REQUIRE(km2->bindings[SECOND].keyCode == 'U');
}

TEST_CASE("Error when opening a non-existent file")
{
    auto p = fs::path{"non-existent-file/really/not-there.zipzip"};
    std::ofstream f(p);
    auto res = sst::plugininfra::misc_platform::getLastSystemError();
    REQUIRE(!f);
    INFO(res);
    REQUIRE(!res.empty());
    std::cout << "Forced ErrorMessage is [" << res << "]" << std::endl;
}

namespace
{
struct TiXmlCharProbe : TiXmlBase
{
    static const char *getChar(const char *p, char *value, int *length)
    {
        return GetChar(p, value, length, TIXML_ENCODING_UTF8);
    }
};
} // namespace

TEST_CASE("A truncated UTF-8 sequence stops at the end of the text")
{
    SECTION("Reading a character never steps past the terminator")
    {
        const char text[] = "\xF4";
        char value[4]{};
        int length{0};
        auto next = TiXmlCharProbe::getChar(text, value, &length);
        REQUIRE(next - text == 1);
        REQUIRE(*next == 0);
    }

    SECTION("A document ending mid-sequence parses within its buffer")
    {
        // exactly sized so an address sanitizer sees any read past the end
        const std::string xml = "<?xml version=\"1.0\" encoding=\"UTF-8\"?><wtmeta>x\xF4";
        auto buffer = std::make_unique<char[]>(xml.size() + 1);
        memcpy(buffer.get(), xml.c_str(), xml.size() + 1);

        TiXmlDocument doc;
        doc.Parse(buffer.get(), nullptr, TIXML_ENCODING_UTF8);
        REQUIRE(doc.Error());
    }
}

int main(int argc, char **argv)
{
    int result = Catch::Session().run(argc, argv);
    return result;
}

TEST_CASE("Temporary directory")
{
    namespace paths = sst::plugininfra::paths;

    auto a = paths::createTemporaryDirectory("sstpi-test");
    auto b = paths::createTemporaryDirectory("sstpi-test");
    INFO("made " << a.u8string() << " and " << b.u8string());

    REQUIRE(fs::is_directory(a));
    REQUIRE(fs::is_directory(b));
    REQUIRE(a != b);
    REQUIRE(fs::is_empty(a));
    REQUIRE(a.filename().u8string().rfind("sstpi-test-", 0) == 0);

#if !defined(_WIN32)
    auto others = fs::perms::group_all | fs::perms::others_all;
    REQUIRE((fs::status(a).permissions() & others) == fs::perms::none);
#endif

    fs::remove_all(a);
    fs::remove_all(b);
}
