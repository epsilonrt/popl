/***
    This file is part of popl (program options parser lib)
    Copyright (C) 2015-2021 Johannes Pohl
    Copyright (C) 2026 Pascal JEAN

    This software may be modified and distributed under the terms
    of the MIT license.  See the LICENSE file for details.
***/

#define CATCH_CONFIG_MAIN
#include "catch.hpp"
#include "popl.hpp"
#include <cstdint>

using namespace popl;
using Args = std::vector<std::string>;

namespace
{

void parse(OptionParser& op, const Args& args, int start_index = 1)
{
    std::vector<const char*> argv{"popl"};
    for (const auto& arg : args)
        argv.push_back(arg.c_str());
    op.parse(static_cast<int>(argv.size()), argv.data(), start_index);
}


/// The value of "-x text", for a new option of type Value<T>
template <typename T>
T read(const std::string& text)
{
    OptionParser op;
    auto option = op.add<Value<T>>("x", "xx", "");
    parse(op, {"-x", text});
    return option->value();
}


/// The error of parse(), or -1
int error_of(OptionParser& op, const Args& args)
{
    try
    {
        parse(op, args);
    }
    catch (const invalid_option& e)
    {
        return static_cast<int>(e.error());
    }
    return -1;
}


int code(invalid_option::Error error)
{
    return static_cast<int>(error);
}


std::string ini_file(const std::string& content)
{
    const std::string name = "popl_test.ini";
    std::ofstream(name, std::ios::binary) << content;
    return name;
}


struct Thousands : std::numpunct<char>
{
    char do_thousands_sep() const override
    {
        return ',';
    }
    std::string do_grouping() const override
    {
        return "\3";
    }
};

} // namespace


TEST_CASE("command line")
{
    OptionParser op("Allowed options");
    auto help_option = op.add<Switch>("h", "help", "produce help message");
    auto int_option = op.add<Value<int>>("i", "int", "test for int value", 42);

    parse(op, {"-h"});
    REQUIRE(help_option->count() == 1);
    REQUIRE(int_option->is_set() == false);
    REQUIRE(int_option->count() == 0);
    REQUIRE(int_option->value() == 42);

    SECTION("the results are kept until reset()")
    {
        parse(op, {"-h", "-i5"});
        REQUIRE(help_option->count() == 2);
        op.reset();
        REQUIRE(help_option->count() == 0);
        REQUIRE(int_option->value() == 42);
    }
}


TEST_CASE("syntax")
{
    OptionParser op;
    auto once = op.add<Switch>("1", "once", "");
    auto type = op.add<Value<std::string>>("t", "type", "");
    auto ref = op.add<Value<int>>("r", "ref", "");
    auto rts = op.add<Implicit<int>>("R", "rts", "", -1);

    SECTION("grouped and joined short options, options after the arguments")
    {
        parse(op, {"-1R7", "host", "-t4:int", "-r", "10"});
        REQUIRE(once->is_set());
        REQUIRE(rts->value() == 7);
        REQUIRE(type->value() == "4:int");
        REQUIRE(ref->value() == 10);
        REQUIRE(op.non_option_args() == Args{"host"});
    }
    SECTION("the argument of an implicit option is joined")
    {
        parse(op, {"-R", "/dev/ttyUSB0"});
        REQUIRE(rts->is_set());
        REQUIRE(rts->value() == -1);
        REQUIRE(op.non_option_args() == Args{"/dev/ttyUSB0"});
        op.reset();
        parse(op, {"--rts=7", "--rts", "5"});
        REQUIRE(rts->value(0) == 7);
        REQUIRE(rts->value(1) == -1);
        REQUIRE(op.non_option_args() == Args{"5"});
    }
    SECTION("long options")
    {
        parse(op, {"--once", "--type=a=b", "--ref", "-3"});
        REQUIRE(once->is_set());
        REQUIRE(type->value() == "a=b");
        REQUIRE(ref->value() == -3);
    }
    SECTION("everything after -- is an argument, once")
    {
        parse(op, {"host", "--", "123", "-1568", "-1", "--", "--once"});
        REQUIRE(op.non_option_args() == Args{"host", "123", "-1568", "-1", "--", "--once"});
        REQUIRE(op.unknown_options().empty());
        REQUIRE_FALSE(once->is_set());
    }
    SECTION("- is an argument")
    {
        parse(op, {"-", "-t", "-"});
        REQUIRE(op.non_option_args() == Args{"-"});
        REQUIRE(type->value() == "-");
    }
    SECTION("an empty value does not take the next argument")
    {
        REQUIRE(error_of(op, {"--type=", "next"}) == code(invalid_option::Error::missing_argument));
        REQUIRE(error_of(op, {"--ref=", "5"}) == code(invalid_option::Error::missing_argument));
        REQUIRE(error_of(op, {"-t"}) == code(invalid_option::Error::missing_argument));
        REQUIRE(error_of(op, {"-t", ""}) == code(invalid_option::Error::missing_argument));
    }
    SECTION("first argument")
    {
        parse(op, {"-1", "read", "-r", "5"}, 3);
        REQUIRE_FALSE(once->is_set());
        REQUIRE(ref->value() == 5);
        REQUIRE(op.non_option_args().empty());
    }
}


TEST_CASE("unknown options")
{
    OptionParser op;
    auto help_option = op.add<Switch>("h", "", "");
    op.add<Switch>("", "long-only", "");
    op.add<Switch, Attribute::inactive>("i", "inactive", "");
    REQUIRE_FALSE(op.strict());

    SECTION("listed by default")
    {
        parse(op, {"-hz", "--nothing=1", "--=5", "--long-only=1", "--long-only=", "-i"});
        REQUIRE(help_option->is_set());
        REQUIRE(op.unknown_options() == Args{"-hz", "--nothing=1", "--=5", "--long-only=1", "--long-only=", "-i"});
    }
    SECTION("refused in strict mode, with their exact name")
    {
        op.set_strict();
        REQUIRE(op.strict());
        for (const auto& arg : Args{"-hz", "--nothing", "--=5", "--inactive"})
        {
            const std::string name = (arg == "-hz") ? "-z" : arg;
            try
            {
                parse(op, {arg});
                FAIL("no exception for " << arg);
            }
            catch (const invalid_option& e)
            {
                REQUIRE(e.error() == invalid_option::Error::unknown_option);
                REQUIRE(e.option() == nullptr);
                REQUIRE(e.value() == name);
                REQUIRE(std::string(e.what()) == "unknown option: '" + name + "'");
            }
        }
    }
    SECTION("options without short or long name are not found")
    {
        REQUIRE_THROWS_AS(op.get_option<Switch>(""), std::invalid_argument);
        REQUIRE_THROWS_AS(op.get_option<Switch>('\0'), std::invalid_argument);
        parse(op, {"-h"});
        REQUIRE(op.is_set('h'));
        REQUIRE_FALSE(op.is_set("long-only"));
        REQUIRE_FALSE(op.is_set(""));
        REQUIRE_FALSE(op.is_set('\0'));
    }
}


TEST_CASE("integers")
{
    REQUIRE(read<int>("-5") == -5);
    REQUIRE(read<int>("+5") == 5);
    REQUIRE(read<int>(" 12 ") == 12);
    REQUIRE(read<int>("010") == 10);
    REQUIRE(read<int>("0x20") == 32);
    REQUIRE(read<int>("-0XfF") == -255);
    REQUIRE(read<std::uint8_t>("5") == 5);
    REQUIRE(read<std::uint8_t>("255") == 255);
    REQUIRE(read<std::int8_t>("-128") == -128);
    REQUIRE(read<char>("5") == '5');
    REQUIRE(read<unsigned>("-0") == 0);
    REQUIRE(read<std::int64_t>("-9223372036854775808") == (std::numeric_limits<std::int64_t>::min)());
    REQUIRE(read<std::int64_t>("9223372036854775807") == (std::numeric_limits<std::int64_t>::max)());
    REQUIRE(read<std::uint64_t>("18446744073709551615") == (std::numeric_limits<std::uint64_t>::max)());

    for (const auto& text : Args{"abc", "12abc", "0x", "0xg", "x20", "-", "--5", "1.5", " ", "2147483648", "-2147483649", "0x100000000", "99999999999999999999999"})
    {
        INFO(text);
        REQUIRE_THROWS_AS(read<int>(text), invalid_option);
    }
    REQUIRE_THROWS_AS(read<unsigned>("-5"), invalid_option);
    REQUIRE_THROWS_AS(read<std::uint8_t>("256"), invalid_option);
    REQUIRE_THROWS_AS(read<std::int8_t>("-129"), invalid_option);
    REQUIRE_THROWS_AS(read<std::int64_t>("-9223372036854775809"), invalid_option);
    REQUIRE_THROWS_AS(read<std::uint64_t>("18446744073709551616"), invalid_option);

    OptionParser op;
    op.add<Value<int>>("i", "", "");
    REQUIRE(error_of(op, {"-i", "1 2"}) == code(invalid_option::Error::too_many_arguments));
    REQUIRE(error_of(op, {"-i", "12abc"}) == code(invalid_option::Error::invalid_argument));
}


TEST_CASE("other types")
{
    REQUIRE(read<double>("1.5") == 1.5);
    REQUIRE(read<double>("1e3 ") == 1000);
    REQUIRE_THROWS_AS(read<double>("1.5abc"), invalid_option);
    REQUIRE_THROWS_AS(read<double>("1 2"), invalid_option);
    REQUIRE(read<std::string>("two words") == "two words");
    REQUIRE(read<bool>("True"));
    REQUIRE(read<bool>("yes"));
    REQUIRE_FALSE(read<bool>("0"));
    REQUIRE_FALSE(read<bool>("OFF"));
    REQUIRE_THROWS_AS(read<bool>("maybe"), invalid_option);

    OptionParser op;
    op.add<Value<bool>>("b", "", "");
    REQUIRE(error_of(op, {"-b"}) == code(invalid_option::Error::missing_argument));
}


TEST_CASE("the locale of the program is not used")
{
    const std::locale previous = std::locale::global(std::locale(std::locale::classic(), new Thousands));
    OptionParser op;
    op.add<Value<int>>("b", "baud", "", 19200);
    const std::string help = op.help();
    double number = 0;
    bool refused = false;
    try
    {
        number = read<double>("1000.5");
        read<double>("1,000");
    }
    catch (const invalid_option&)
    {
        refused = true;
    }
    std::locale::global(previous);
    REQUIRE(help.find("(=19200)") != std::string::npos);
    REQUIRE(number == 1000.5);
    REQUIRE(refused);
}


TEST_CASE("required option")
{
    OptionParser op;
    op.add<Value<int>, Attribute::required>("i", "int", "");
    REQUIRE(error_of(op, {}) == code(invalid_option::Error::missing_option));
    REQUIRE(error_of(op, {"-i5"}) == -1);
}


TEST_CASE("assigned variable")
{
    int number = 0;
    bool flag = true;
    OptionParser op;
    op.add<Value<int>>("i", "", "", 42, &number);
    op.add<Switch>("f", "", "", &flag);
    REQUIRE(number == 42);
    REQUIRE_FALSE(flag);
    parse(op, {"-i1", "-i2", "-f"});
    REQUIRE(number == 2);
    REQUIRE(flag);
    op.reset();
    REQUIRE(number == 42);
    REQUIRE_FALSE(flag);
}


TEST_CASE("option names")
{
    OptionParser op;
    op.add<Switch>("h", "help", "");
    REQUIRE_THROWS_AS(op.add<Switch>("h", "", ""), std::invalid_argument);
    REQUIRE_THROWS_AS(op.add<Switch>("", "help", ""), std::invalid_argument);
    REQUIRE_THROWS_AS(op.add<Switch>("", "", ""), std::invalid_argument);
    REQUIRE_THROWS_AS(op.add<Switch>("xy", "", ""), std::invalid_argument);
    REQUIRE_THROWS_AS(op.get_option<Value<int>>("help"), std::invalid_argument);
    REQUIRE(op.get_option<Switch>('h') == op.get_option<Switch>("help"));
}


TEST_CASE("config file")
{
    OptionParser op("Allowed options");
    auto int_option = op.add<Value<int>>("i", "section.integer", "test for int value", 42);

    REQUIRE(op.parse("test.conf"));
    REQUIRE(int_option->is_set() == true);
    REQUIRE(int_option->count() == 1);
    REQUIRE(int_option->value() == 23);
}


TEST_CASE("ini files")
{
    OptionParser op;
    auto on = op.add<Switch>("", "on", "");
    auto off = op.add<Switch>("", "off", "");
    auto text = op.add<Value<std::string>>("", "text", "");

    SECTION("missing file")
    {
        REQUIRE_FALSE(op.parse("does/not/exist.ini"));
    }
    SECTION("switches, comments, line ends of Windows, UTF-8")
    {
        REQUIRE(op.parse(ini_file("# comment\r\n\r\non = true\r\noff = false\r\ntext = \xc3\xa9t\xc3\xa9 \r\n")));
        REQUIRE(on->is_set());
        REQUIRE_FALSE(off->is_set());
        REQUIRE(text->value() == "\xc3\xa9t\xc3\xa9");
    }
    SECTION("a wrong switch is refused")
    {
        REQUIRE_THROWS_AS(op.parse(ini_file("on = maybe\n")), invalid_option);
    }
    SECTION("unknown keys and lines without value")
    {
        const std::string name = ini_file("on\n[a]\nkey = 1\n= 5\n");
        REQUIRE(op.parse(name));
        REQUIRE_FALSE(on->is_set());
        REQUIRE(op.unknown_options() == Args{"on", "a.key", "= 5"});
        op.set_strict();
        REQUIRE_THROWS_AS(op.parse(name), invalid_option);
    }
}


TEST_CASE("help")
{
    OptionParser op("Allowed options");
    op.add<Switch, Attribute::hidden>("", "a-very-long-hidden-option-name", "");
    op.add<Switch, Attribute::expert>("e", "expert", "");
    op.add<Switch>("h", "help", "produce help\nmessage");
    op.add<Value<std::uint8_t>>("n", "", "number", std::uint8_t{65});
    op.add<Implicit<int>>("", "imp", "implicit", 5);

    REQUIRE(op.help() == "Allowed options:\n"
                         "  -h, --help        produce help\n"
                         "                    message\n"
                         "  -n arg (=65)      number\n"
                         "  --imp [=arg(=5)]  implicit\n");
    REQUIRE(op.help(Attribute::expert).find("--expert") != std::string::npos);
    REQUIRE_THROWS_AS(op.help(Attribute::hidden), std::invalid_argument);

    const BashCompletionOptionPrinter bash(&op, "popl");
    REQUIRE(bash.print().find("--expert") == std::string::npos);
    REQUIRE(bash.print(Attribute::expert).find("--expert") != std::string::npos);
    REQUIRE(bash.print(Attribute::expert).find("hidden") == std::string::npos);
}


TEST_CASE("man page")
{
    OptionParser op;
    op.add<Switch>("h", "my-opt", ".first\n'second \\n");
    REQUIRE(GroffOptionPrinter(&op).print() == ".TP\n\\fB\\-h, \\-\\-my\\-opt\\fR\n\\&.first\n\\&'second \\en\n");
}
