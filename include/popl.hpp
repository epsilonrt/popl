/***
     ____   __  ____  __
    (  _ \ /  \(  _ \(  )
     ) __/(  O )) __// (_/\
    (__)   \__/(__)  \____/
    version 1.4.1
    https://github.com/epsilonrt/popl
    (maintained fork of https://github.com/badaix/popl)

    This file is part of popl (program options parser lib)
    Copyright (C) 2015-2021 Johannes Pohl
    Copyright (C) 2026 Pascal JEAN

    This software may be modified and distributed under the terms
    of the MIT license.  See the LICENSE file for details.
***/

/// checked with clang-tidy:
/// run-clang-tidy-3.8.py -header-filter='.*'
/// -checks='*,-misc-definitions-in-headers,-google-readability-braces-around-statements,-readability-braces-around-statements,-cppcoreguidelines-pro-bounds-pointer-arithmetic,-google-build-using-namespace,-google-build-using-namespace'

/// @file
/// The whole library: include this file, nothing else is needed.

#ifndef POPL_HPP
#define POPL_HPP

#ifndef NOMINMAX
/// Without it, windows.h defines macros named min and max
#define NOMINMAX
#endif // NOMINMAX

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <limits>
#include <locale>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>


/// Program options parser library
namespace popl
{

/// Version of popl
#define POPL_VERSION "1.4.1"


/// Option's argument type
enum class Argument
{
    no = 0,   ///< the option never takes an argument, like Switch
    required, ///< the option always requires an argument, like Value
    optional  ///< the option may take an argument, like Implicit
};


/// Option's attribute
enum class Attribute
{
    inactive = 0, ///< the option is not parsed: it is handled as an unknown option
    hidden = 1,   ///< the option is active, but does not show up in the help message
    required = 2, ///< the option must be set on the command line, otherwise parse() throws an invalid_option exception
    optional = 3, ///< the option may be omitted. Default attribute.
    advanced = 4, ///< the option only shows up in the advanced and expert help messages
    expert = 5    ///< the option only shows up in the expert help message
};


/// Option name type. Used in invalid_option exception.
enum class OptionName
{
    unspecified, ///< not specified
    short_name,  ///< the option's short name
    long_name    ///< the option's long name
};


namespace detail
{

/// Integers, that are neither booleans nor characters. int8_t and uint8_t are integers.
template <typename T>
struct is_integer : std::integral_constant<bool, std::is_integral<T>::value && !std::is_same<T, bool>::value && !std::is_same<T, char>::value &&
                                                     !std::is_same<T, wchar_t>::value && !std::is_same<T, char16_t>::value && !std::is_same<T, char32_t>::value>
{
};


enum class ReadResult
{
    ok,
    invalid,
    too_many
};


/// Read an integer: decimal, or hexadecimal with the prefix 0x. A leading 0 does not mean octal.
/// The values that T cannot hold are refused.
template <typename T>
inline typename std::enable_if<is_integer<T>::value, ReadResult>::type read(const std::string& str, T& value)
{
    auto is_space = [](char c) { return (c == ' ') || ((c >= '\t') && (c <= '\r')); };
    size_t pos = 0;
    size_t end = str.size();
    while ((pos < end) && is_space(str[pos]))
        ++pos;
    while ((end > pos) && is_space(str[end - 1]))
        --end;

    bool negative = false;
    if ((pos < end) && ((str[pos] == '-') || (str[pos] == '+')))
        negative = (str[pos++] == '-');

    unsigned base = 10;
    if ((end - pos > 2) && (str[pos] == '0') && ((str[pos + 1] == 'x') || (str[pos + 1] == 'X')))
    {
        base = 16;
        pos += 2;
    }
    if (pos == end)
        return ReadResult::invalid;

    unsigned long long limit = static_cast<unsigned long long>((std::numeric_limits<T>::max)());
    if (negative)
        limit = std::is_signed<T>::value ? limit + 1 : 0;

    unsigned long long number = 0;
    for (; pos < end; ++pos)
    {
        const char c = str[pos];
        unsigned digit;
        if ((c >= '0') && (c <= '9'))
            digit = static_cast<unsigned>(c - '0');
        else if ((base == 16) && (c >= 'a') && (c <= 'f'))
            digit = static_cast<unsigned>(c - 'a') + 10;
        else if ((base == 16) && (c >= 'A') && (c <= 'F'))
            digit = static_cast<unsigned>(c - 'A') + 10;
        else
            return is_space(c) ? ReadResult::too_many : ReadResult::invalid;
        if ((digit > limit) || (number > (limit - digit) / base))
            return ReadResult::invalid;
        number = number * base + digit;
    }

    if (negative && (number > 0))
        value = static_cast<T>(-static_cast<long long>(number - 1) - 1);
    else
        value = static_cast<T>(number);
    return ReadResult::ok;
}


/// Read a value of another type with its operator>>, whatever the locale of the program is
template <typename T>
inline typename std::enable_if<!is_integer<T>::value, ReadResult>::type read(const std::string& str, T& value)
{
    std::istringstream is(str);
    is.imbue(std::locale::classic());
    if (!(is >> value))
        return ReadResult::invalid;
    if (!is.eof())
        is >> std::ws;
    if (is.eof())
        return ReadResult::ok;
    T next{};
    return (is >> next) ? ReadResult::too_many : ReadResult::invalid;
}


template <typename T>
inline typename std::enable_if<is_integer<T>::value>::type write(std::ostream& out, const T& value)
{
    out << +value; // not a character for int8_t and uint8_t
}


template <typename T>
inline typename std::enable_if<!is_integer<T>::value>::type write(std::ostream& out, const T& value)
{
    out << value;
}


/// Convert the text of a boolean
/// @return false if it is not a boolean
inline bool read_bool(std::string str, bool& value)
{
    std::transform(str.begin(), str.end(), str.begin(), [](char c) { return ((c >= 'A') && (c <= 'Z')) ? static_cast<char>(c - 'A' + 'a') : c; });
    if ((str == "1") || (str == "true") || (str == "yes") || (str == "on"))
        value = true;
    else if ((str == "0") || (str == "false") || (str == "no") || (str == "off"))
        value = false;
    else
        return false;
    return true;
}

} // namespace detail


/// Abstract Base class for Options
/**
 * Holds just configuration data, no runtime data.
 * Option is not bound to a special type "T"
 */
class Option
{
    friend class OptionParser;

public:
    /// Construct an Option
    /// @param short_name the options's short name. Must be empty or one character.
    /// @param long_name the option's long name. Can be empty.
    /// @param description the Option's description that will be shown in the help message
    Option(const std::string& short_name, const std::string& long_name, std::string description);

    /// Destructor
    virtual ~Option() = default;

    /// default copy constructor
    Option(const Option&) = default;

    /// default move constructor
    Option(Option&&) = default;

    /// default assignment operator
    Option& operator=(const Option&) = default;

    /// default move assignment operator
    Option& operator=(Option&&) = default;

    /// Get the Option's short name
    /// @return character of the options's short name or 0 if no short name is defined
    char short_name() const;

    /// Get the Option's long name
    /// @return the long name of the Option. Empty string if no long name is defined
    std::string long_name() const;

    /// Get the Option's long or short name
    /// @param what_name the option's name to return
    /// @param with_hypen precede the returned name with a (double-)hyphen
    /// @return the requested name of the Option. Empty string if not defined.
    std::string name(OptionName what_name, bool with_hypen = false) const;

    /// Get the Option's description
    /// @return the description
    std::string description() const;

    /// Get the Option's default value
    /// @param out stream to write the default value to
    /// @return true if a default value is available, false if not
    virtual bool get_default(std::ostream& out) const = 0;

    /// Set the Option's attribute
    /// @param attribute
    void set_attribute(const Attribute& attribute);

    /// Get the Option's attribute
    /// @return the Options's attribute
    Attribute attribute() const;

    /// Get the Option's argument type
    /// @return argument type (no, required, optional)
    virtual Argument argument_type() const = 0;

    /// Check how often the Option is set on command line
    /// @return the Option's count on command line
    virtual size_t count() const = 0;

    /// Check if the Option is set
    /// @return true if set at least once
    virtual bool is_set() const = 0;


protected:
    /// Parse the command line option and fill the internal data structure
    /// @param what_name short or long option name
    /// @param value the value as given on command line
    virtual void parse(OptionName what_name, const char* value) = 0;

    /// Parse the value given to the option in an ini file
    /// @param value the text after the '='
    virtual void parse_ini(const char* value)
    {
        parse(OptionName::long_name, value);
    }

    /// Clear the internal data structure
    virtual void clear() = 0;

    std::string short_name_;  ///< empty, or one character
    std::string long_name_;   ///< may be empty
    std::string description_; ///< shown in the help message
    Attribute attribute_;     ///< Attribute::optional by default
};



/// Value option with optional default value
/**
 * If set, it requires an argument
 */
template <class T>
class Value : public Option
{
public:
    /// Construct a Value Option
    /// @param short_name the option's short name. Must be empty or one character.
    /// @param long_name the option's long name. Can be empty.
    /// @param description the Option's description that will be shown in the help message
    Value(const std::string& short_name, const std::string& long_name, const std::string& description);

    /// Construct a Value Option
    /// @param short_name the option's short name. Must be empty or one character.
    /// @param long_name the option's long name. Can be empty.
    /// @param description the Option's description that will be shown in the help message
    /// @param default_val the Option's default value
    /// @param assign_to pointer to a variable to assign the parsed command line value to
    Value(const std::string& short_name, const std::string& long_name, const std::string& description, const T& default_val, T* assign_to = nullptr);

    /// Check how often the Option is set
    /// @return the number of values
    size_t count() const override;

    /// Check if the Option is set. A default value does not count.
    /// @return true if set at least once
    bool is_set() const override;

    /// Assign the last parsed command line value to "var"
    /// @param var pointer to the variable the value is written to. It must exist as long as the Option.
    void assign_to(T* var);

    /// Manually set the Option's value. Deletes the current values.
    /// @param value the new value of the option
    void set_value(const T& value);

    /// Get the Option's value, or its default value if it is not set.
    /// Throws std::out_of_range if there is none at index idx
    /// @param idx the zero based index of the value (if set multiple times)
    /// @return the Option's value at index "idx"
    T value(size_t idx = 0) const;

    /// Get the Option's value, or a default value if there is none at index idx
    /// @param default_value returned if the Option has no default value of its own
    /// @param idx the zero based index of the value (if set multiple times)
    /// @return the Option's value at index "idx", or else its default value, or else default_value
    T value_or(const T& default_value, size_t idx = 0) const;

    /// Set the Option's default value
    /// @param value the default value if not specified on command line
    void set_default(const T& value);

    /// Check if the Option has a default value
    /// @return true if the Option has a default value
    bool has_default() const;

    /// Get the Option's default value. Throws std::runtime_error if there is none.
    /// @return the Option's default value
    T get_default() const;

    /// Write the Option's default value
    /// @param out stream to write the default value to
    /// @return true if a default value is available, false if not
    bool get_default(std::ostream& out) const override;

    /// Get the Option's argument type
    /// @return Argument::required
    Argument argument_type() const override;

protected:
    /// Convert the text given on the command line, and add it to the values.
    /// Throws invalid_option if it is missing or not valid for T
    /// @param what_name short or long option name
    /// @param value the text
    void parse(OptionName what_name, const char* value) override;
    std::unique_ptr<T> default_; ///< default value, nullptr if there is none

    /// Copy the last value, or the default value, to the variable given to assign_to()
    virtual void update_reference();

    /// Add a value to the previous ones
    /// @param value the new value
    virtual void add_value(const T& value);

    /// Delete the values. The default value is kept.
    void clear() override;

    T* assign_to_;          ///< variable given to assign_to(), or nullptr
    std::vector<T> values_; ///< the values, in the order of the command line
};



/// Value option with implicit default value
/**
 * If set, an argument is optional:
 * -without argument it carries the implicit default value
 * -with argument it carries the explicit value
 * The argument is part of the same command line argument: "-i5" or "--int=5". In "-i 5" or
 * "--int 5", 5 is a non option argument, since the option may be used without argument.
 */
template <class T>
class Implicit : public Value<T>
{
public:
    /// Construct an Implicit Option
    /// @param short_name the option's short name. Must be empty or one character.
    /// @param long_name the option's long name. Can be empty.
    /// @param description the Option's description that will be shown in the help message
    /// @param implicit_val the value of the option without argument. It is also its default value.
    /// @param assign_to pointer to a variable to assign the parsed command line value to
    Implicit(const std::string& short_name, const std::string& long_name, const std::string& description, const T& implicit_val, T* assign_to = nullptr);

    /// Get the Option's argument type
    /// @return Argument::optional
    Argument argument_type() const override;

protected:
    /// Add the value given on the command line, or the implicit value if there is none
    /// @param what_name short or long option name
    /// @param value the text, may be empty
    void parse(OptionName what_name, const char* value) override;
};



/// Value option without value
/**
 * Does not require an argument
 * Can be either set or not set
 */
class Switch : public Value<bool>
{
public:
    /// Construct a Switch Option
    /// @param short_name the option's short name. Must be empty or one character.
    /// @param long_name the option's long name. Can be empty.
    /// @param description the Option's description that will be shown in the help message
    /// @param assign_to pointer to a variable that is true if the option is set, false if not
    Switch(const std::string& short_name, const std::string& long_name, const std::string& description, bool* assign_to = nullptr);

    /// A Switch is always false by default
    void set_default(const bool& value) = delete;

    /// Get the Option's argument type
    /// @return Argument::no
    Argument argument_type() const override;

protected:
    /// Set the switch
    /// @param what_name not used
    /// @param value not used
    void parse(OptionName what_name, const char* value) override;

    /// Set the switch, unless the value given in the ini file is false
    /// @param value the text after the '='
    void parse_ini(const char* value) override;
};



/// Shared pointer to an Option of any type
using Option_ptr = std::shared_ptr<Option>;

/// OptionParser manages all Options
/**
 * Add Options (Option_Type = Value<T>, Implicit<T> or Switch) with "add<Option_Type>(option params)"
 * Call "parse(argc, argv)" to trigger parsing of the options and to
 * fill "non_option_args" and "unknown_options"
 */
class OptionParser
{
public:
    /// Construct the OptionParser
    /// @param description used for the help message
    explicit OptionParser(std::string description = "");

    /// Destructor
    virtual ~OptionParser() = default;

    /// Add an Option, for example `add<Value<int>>("i", "int", "description for the -i option")`.
    /// Throws std::invalid_argument if another Option already has one of its names
    /// @tparam T the option type (Value, Switch, Implicit)
    /// @tparam attribute the Option's attribute (inactive, hidden, required, optional, ...)
    /// @tparam Ts the types of the parameters
    /// @param params the parameters of the constructor of T
    /// @return the new Option
    template <typename T, Attribute attribute, typename... Ts>
    std::shared_ptr<T> add(Ts&&... params);

    /// Add an Option, for example `add<Value<int>>("i", "int", "description for the -i option")`.
    /// Throws std::invalid_argument if another Option already has one of its names
    /// @tparam T the option type (Value, Switch, Implicit)
    /// @tparam Ts the types of the parameters
    /// @param params the parameters of the constructor of T
    /// @return the new Option
    template <typename T, typename... Ts>
    std::shared_ptr<T> add(Ts&&... params);

    /// Parse an ini file into the added Options.
    /// The keys without option, and the lines without '=', are added to unknown_options()
    /// @param ini_filename full path of the ini file
    /// @return false if the file cannot be read
    bool parse(const std::string& ini_filename);

    /// Parse the command line into the added Options.
    /// The previous results are kept, see reset()
    /// Throws invalid_option if an argument is wrong or missing, or if a required Option is not set
    /// @param argc command line argument count
    /// @param argv command line arguments
    /// @param start_index index of the first argument to parse
    void parse(int argc, const char* const argv[], int start_index = 1);

    /// Refuse the unknown options: parse() throws an invalid_option exception, instead of
    /// adding them to unknown_options()
    /// @param strict true to refuse them, false by default
    void set_strict(bool strict = true);

    /// Check if the unknown options are refused
    /// @return true if they are
    bool strict() const;

    /// Delete all parsed options
    void reset();

    /// Produce a help message
    /// @param max_attribute show options up to this level (optional, advanced, expert)
    /// @return the help message
    std::string help(const Attribute& max_attribute = Attribute::optional) const;

    /// Get the OptionParser's description
    /// @return the description as given during construction
    std::string description() const;

    /// Get all options that were added with "add"
    /// @return a vector of the contained Options
    const std::vector<Option_ptr>& options() const;

    /// Get command line arguments without option.
    /// e.g. "-i 5 hello" => hello
    /// e.g. "-i 5 -- from here non option args" => "from", "here", "non", "option", "args"
    /// @return vector of the "stand-alone" command line arguments
    const std::vector<std::string>& non_option_args() const;

    /// Get unknown command options.
    /// e.g. '--some_unknown_option="hello"'
    /// @return vector of the unknown options
    const std::vector<std::string>& unknown_options() const;

    /// Check if an Option is set by its long name
    /// @param long_name the Option's long name
    /// @return true if set at least once, false if not or if there is no such option
    bool is_set(const std::string& long_name) const;

    /// Check if an Option is set by its short name
    /// @param short_name the Option's short name
    /// @return true if set at least once, false if not or if there is no such option
    bool is_set(char short_name) const;

    /// Get an Option by its long name.
    /// Throws std::invalid_argument if there is none, or if it has another type
    /// @tparam T the option type (Value, Switch, Implicit)
    /// @param long_name the Option's long name
    /// @return the Option
    template <typename T>
    std::shared_ptr<T> get_option(const std::string& long_name) const;

    /// Get an Option by its short name.
    /// Throws std::invalid_argument if there is none, or if it has another type
    /// @tparam T the option type (Value, Switch, Implicit)
    /// @param short_name the Option's short name
    /// @return the Option
    template <typename T>
    std::shared_ptr<T> get_option(char short_name) const;

protected:
    std::vector<Option_ptr> options_;          ///< see options()
    std::string description_;                  ///< see description()
    std::vector<std::string> non_option_args_; ///< see non_option_args()
    std::vector<std::string> unknown_options_; ///< see unknown_options()
    bool strict_ = false;                      ///< see set_strict()

    /// Add an argument to unknown_options(), or throw invalid_option in strict mode
    /// @param arg the argument to add
    /// @param name the name of the unknown option, for the exception
    /// @param what_name short or long option name
    void add_unknown(const std::string& arg, const std::string& name, OptionName what_name);

    /// Find an Option by its long name
    /// @param long_name the Option's long name
    /// @return the Option, nullptr if there is none
    Option_ptr find_option(const std::string& long_name) const;

    /// Find an Option by its short name
    /// @param short_name the Option's short name
    /// @return the Option, nullptr if there is none
    Option_ptr find_option(char short_name) const;
};



/// Exception thrown by OptionParser::parse
/**
 * option() is only valid as long as the OptionParser exists, and is nullptr for an unknown option
 */
class invalid_option : public std::invalid_argument
{
public:
    /// Reason of the exception
    enum class Error
    {
        missing_argument,   ///< the option requires an argument
        invalid_argument,   ///< the argument is not valid for the type of the option
        too_many_arguments, ///< the argument holds several values
        missing_option,     ///< an option with the attribute "required" is not set
        unknown_option      ///< there is no such option, see OptionParser::set_strict
    };

    /// Constructor
    /// @param option the wrong option, nullptr if it is unknown
    /// @param error the reason
    /// @param what_name short or long option name
    /// @param value the wrong argument, or the name of the unknown option
    /// @param text the message returned by what()
    invalid_option(const Option* option, invalid_option::Error error, OptionName what_name, std::string value, const std::string& text)
        : std::invalid_argument(text.c_str()), option_(option), error_(error), what_name_(what_name), value_(std::move(value))
    {
    }

    /// Constructor, without name nor value
    /// @param option the wrong option, nullptr if it is unknown
    /// @param error the reason
    /// @param text the message returned by what()
    invalid_option(const Option* option, invalid_option::Error error, const std::string& text)
        : invalid_option(option, error, OptionName::unspecified, "", text)
    {
    }

    /// Get the wrong option
    /// @return the option, nullptr if it is unknown
    const Option* option() const
    {
        return option_;
    }

    /// Get the reason of the exception
    /// @return the reason
    Error error() const
    {
        return error_;
    }

    /// Get the kind of name used on the command line
    /// @return short or long name, or OptionName::unspecified
    OptionName what_name() const
    {
        return what_name_;
    }

    /// Get the wrong text
    /// @return the wrong argument, or the name of the unknown option. May be empty.
    std::string value() const
    {
        return value_;
    }

private:
    const Option* option_;
    Error error_;
    OptionName what_name_;
    std::string value_;
};



/// Base class for an OptionPrinter
/**
 * OptionPrinter creates a help message for a given OptionParser
 */
class OptionPrinter
{
public:
    /// Constructor
    /// @param option_parser the OptionParser to create the help message from
    explicit OptionPrinter(const OptionParser* option_parser) : option_parser_(option_parser)
    {
    }

    /// Destructor
    virtual ~OptionPrinter() = default;

    /// Create a help message
    /// @param max_attribute show options up to this level (optional, advanced, expert)
    /// @return the help message
    virtual std::string print(const Attribute& max_attribute = Attribute::optional) const = 0;

protected:
    const OptionParser* option_parser_; ///< the OptionParser to describe
};



/// Option printer for the console
/**
 * Standard console option printer
 * Creates a human readable help message
 */
class ConsoleOptionPrinter : public OptionPrinter
{
public:
    /// Constructor
    /// @param option_parser the OptionParser to create the help message from
    explicit ConsoleOptionPrinter(const OptionParser* option_parser);
    ~ConsoleOptionPrinter() override = default;

    std::string print(const Attribute& max_attribute = Attribute::optional) const override;

private:
    std::string to_string(Option_ptr option) const;
};



/// Option printer for man pages
/**
 * Creates help messages in groff format that can be used in man pages
 */
class GroffOptionPrinter : public OptionPrinter
{
public:
    /// Constructor
    /// @param option_parser the OptionParser to create the help message from
    explicit GroffOptionPrinter(const OptionParser* option_parser);
    ~GroffOptionPrinter() override = default;

    std::string print(const Attribute& max_attribute = Attribute::optional) const override;

private:
    std::string to_string(Option_ptr option) const;
    static std::string escape(const std::string& text);
};



/// Option printer for bash completion
/**
 * Creates a script with all options (short and long) that can be used for bash completion
 */
class BashCompletionOptionPrinter : public OptionPrinter
{
public:
    /// Constructor
    /// @param option_parser the OptionParser to create the script from
    /// @param program_name the program to complete
    BashCompletionOptionPrinter(const OptionParser* option_parser, std::string program_name);
    ~BashCompletionOptionPrinter() override = default;

    std::string print(const Attribute& max_attribute = Attribute::optional) const override;

private:
    std::string program_name_;
};



/// @cond implementation

/// Option implementation /////////////////////////////////

inline Option::Option(const std::string& short_name, const std::string& long_name, std::string description)
    : short_name_(short_name), long_name_(long_name), description_(std::move(description)), attribute_(Attribute::optional)
{
    if (short_name.size() > 1)
        throw std::invalid_argument("length of short name must be <= 1: '" + short_name + "'");

    if (short_name.empty() && long_name.empty())
        throw std::invalid_argument("short and long name are empty");
}


inline char Option::short_name() const
{
    if (!short_name_.empty())
        return short_name_[0];
    return 0;
}


inline std::string Option::long_name() const
{
    return long_name_;
}


inline std::string Option::name(OptionName what_name, bool with_hypen) const
{
    if (what_name == OptionName::short_name)
        return short_name_.empty() ? "" : ((with_hypen ? "-" : "") + short_name_);
    if (what_name == OptionName::long_name)
        return long_name_.empty() ? "" : ((with_hypen ? "--" : "") + long_name_);
    return "";
}


inline std::string Option::description() const
{
    return description_;
}


inline void Option::set_attribute(const Attribute& attribute)
{
    attribute_ = attribute;
}


inline Attribute Option::attribute() const
{
    return attribute_;
}



/// Value implementation /////////////////////////////////

template <class T>
inline Value<T>::Value(const std::string& short_name, const std::string& long_name, const std::string& description)
    : Option(short_name, long_name, description), assign_to_(nullptr)
{
}


template <class T>
inline Value<T>::Value(const std::string& short_name, const std::string& long_name, const std::string& description, const T& default_val, T* assign_to)
    : Value<T>(short_name, long_name, description)
{
    assign_to_ = assign_to;
    set_default(default_val);
}


template <class T>
inline size_t Value<T>::count() const
{
    return values_.size();
}


template <class T>
inline bool Value<T>::is_set() const
{
    return !values_.empty();
}


template <class T>
inline void Value<T>::assign_to(T* var)
{
    assign_to_ = var;
    update_reference();
}


template <class T>
inline void Value<T>::set_value(const T& value)
{
    clear();
    add_value(value);
}

template <class T>
inline T Value<T>::value_or(const T& default_value, size_t idx) const
{
    if (idx < values_.size())
        return values_[idx];
    else if (default_)
        return *default_;
    else
        return default_value;
}

template <class T>
inline T Value<T>::value(size_t idx) const
{
    if (!this->is_set() && default_)
        return *default_;

    if (!is_set() || (idx >= count()))
    {
        std::stringstream optionStr;
        if (!is_set())
            optionStr << "option not set: \"";
        else
            optionStr << "index out of range (" << idx << ") for \"";

        if (short_name() != 0)
            optionStr << "-" << short_name();
        else
            optionStr << "--" << long_name();

        optionStr << "\"";
        throw std::out_of_range(optionStr.str());
    }

    return values_[idx];
}



template <class T>
inline void Value<T>::set_default(const T& value)
{
    this->default_.reset(new T);
    *this->default_ = value;
    update_reference();
}


template <class T>
inline bool Value<T>::has_default() const
{
    return (this->default_ != nullptr);
}


template <class T>
inline T Value<T>::get_default() const
{
    if (!has_default())
        throw std::runtime_error("no default value set");
    return *this->default_;
}


template <class T>
inline bool Value<T>::get_default(std::ostream& out) const
{
    if (!has_default())
        return false;
    std::ostringstream text;
    text.imbue(std::locale::classic());
    detail::write(text, *this->default_);
    out << text.str();
    return true;
}


template <class T>
inline Argument Value<T>::argument_type() const
{
    return Argument::required;
}


template <>
inline void Value<std::string>::parse(OptionName what_name, const char* value)
{
    if ((value == nullptr) || (*value == '\0'))
        throw invalid_option(this, invalid_option::Error::missing_argument, what_name, "", "missing argument for " + name(what_name, true));

    add_value(value);
}


template <>
inline void Value<bool>::parse(OptionName what_name, const char* value)
{
    const std::string strValue(value != nullptr ? value : "");
    if (strValue.empty())
        throw invalid_option(this, invalid_option::Error::missing_argument, what_name, "", "missing argument for " + name(what_name, true));

    bool val = false;
    if (!detail::read_bool(strValue, val))
        throw invalid_option(this, invalid_option::Error::invalid_argument, what_name, strValue,
                             "invalid argument for " + name(what_name, true) + ": '" + strValue + "'");
    add_value(val);
}


template <class T>
inline void Value<T>::parse(OptionName what_name, const char* value)
{
    const std::string strValue(value != nullptr ? value : "");
    if (strValue.empty())
        throw invalid_option(this, invalid_option::Error::missing_argument, what_name, "", "missing argument for " + name(what_name, true));

    T parsed_value{};
    const auto result = detail::read(strValue, parsed_value);
    if (result == detail::ReadResult::invalid)
        throw invalid_option(this, invalid_option::Error::invalid_argument, what_name, strValue,
                             "invalid argument for " + name(what_name, true) + ": '" + strValue + "'");

    if (result == detail::ReadResult::too_many)
        throw invalid_option(this, invalid_option::Error::too_many_arguments, what_name, strValue,
                             "too many arguments for " + name(what_name, true) + ": '" + strValue + "'");

    this->add_value(parsed_value);
}


template <class T>
inline void Value<T>::update_reference()
{
    if (this->assign_to_)
    {
        if (!this->is_set() && default_)
            *this->assign_to_ = *default_;
        else if (this->is_set())
            *this->assign_to_ = values_.back();
    }
}


template <class T>
inline void Value<T>::add_value(const T& value)
{
    values_.push_back(value);
    update_reference();
}


template <class T>
inline void Value<T>::clear()
{
    values_.clear();
    update_reference();
}



/// Implicit implementation /////////////////////////////////

template <class T>
inline Implicit<T>::Implicit(const std::string& short_name, const std::string& long_name, const std::string& description, const T& implicit_val, T* assign_to)
    : Value<T>(short_name, long_name, description, implicit_val, assign_to)
{
}


template <class T>
inline Argument Implicit<T>::argument_type() const
{
    return Argument::optional;
}


template <class T>
inline void Implicit<T>::parse(OptionName what_name, const char* value)
{
    if ((value != nullptr) && (strlen(value) > 0))
        Value<T>::parse(what_name, value);
    else
        this->add_value(*this->default_);
}



/// Switch implementation /////////////////////////////////

inline Switch::Switch(const std::string& short_name, const std::string& long_name, const std::string& description, bool* assign_to)
    : Value<bool>(short_name, long_name, description, false, assign_to)
{
}


inline void Switch::parse(OptionName /*what_name*/, const char* /*value*/)
{
    add_value(true);
}


inline void Switch::parse_ini(const char* value)
{
    // "help = false" does not set the switch
    const std::string strValue(value != nullptr ? value : "");
    bool val = true;
    if (!strValue.empty() && !detail::read_bool(strValue, val))
        throw invalid_option(this, invalid_option::Error::invalid_argument, OptionName::long_name, strValue,
                             "invalid argument for " + name(OptionName::long_name, true) + ": '" + strValue + "'");
    if (val)
        add_value(true);
}


inline Argument Switch::argument_type() const
{
    return Argument::no;
}



/// OptionParser implementation /////////////////////////////////

inline OptionParser::OptionParser(std::string description) : description_(std::move(description))
{
}


template <typename T, typename... Ts>
inline std::shared_ptr<T> OptionParser::add(Ts&&... params)
{
    return add<T, Attribute::optional>(std::forward<Ts>(params)...);
}


template <typename T, Attribute attribute, typename... Ts>
inline std::shared_ptr<T> OptionParser::add(Ts&&... params)
{
    static_assert(std::is_base_of<Option, typename std::decay<T>::type>::value, "type T must be Switch, Value or Implicit");
    std::shared_ptr<T> option = std::make_shared<T>(std::forward<Ts>(params)...);

    for (const auto& o : options_)
    {
        if ((option->short_name() != 0) && (option->short_name() == o->short_name()))
            throw std::invalid_argument("duplicate short option name '-" + std::string(1, option->short_name()) + "'");
        if (!option->long_name().empty() && (option->long_name() == (o->long_name())))
            throw std::invalid_argument("duplicate long option name '--" + option->long_name() + "'");
    }
    option->set_attribute(attribute);
    options_.push_back(option);
    return option;
}


inline std::string OptionParser::description() const
{
    return description_;
}


inline const std::vector<Option_ptr>& OptionParser::options() const
{
    return options_;
}


inline const std::vector<std::string>& OptionParser::non_option_args() const
{
    return non_option_args_;
}


inline const std::vector<std::string>& OptionParser::unknown_options() const
{
    return unknown_options_;
}


inline Option_ptr OptionParser::find_option(const std::string& long_name) const
{
    if (long_name.empty())
        return nullptr; // an option with only a short name

    for (const auto& option : options_)
        if (option->long_name() == long_name)
            return option;
    return nullptr;
}


inline Option_ptr OptionParser::find_option(char short_name) const
{
    if (short_name == 0)
        return nullptr; // an option with only a long name

    for (const auto& option : options_)
        if (option->short_name() == short_name)
            return option;
    return nullptr;
}


template <typename T>
inline std::shared_ptr<T> OptionParser::get_option(const std::string& long_name) const
{
    Option_ptr option = find_option(long_name);
    if (!option)
        throw std::invalid_argument("option not found: " + long_name);
    auto result = std::dynamic_pointer_cast<T>(option);
    if (!result)
        throw std::invalid_argument("cannot cast option to T: " + long_name);
    return result;
}


template <typename T>
inline std::shared_ptr<T> OptionParser::get_option(char short_name) const
{
    Option_ptr option = find_option(short_name);
    if (!option)
        throw std::invalid_argument("option not found: " + std::string(1, short_name));
    auto result = std::dynamic_pointer_cast<T>(option);
    if (!result)
        throw std::invalid_argument("cannot cast option to T: " + std::string(1, short_name));
    return result;
}

inline bool OptionParser::is_set(const std::string& long_name) const
{
    const Option_ptr option = find_option(long_name);
    return option && option->is_set();
}


inline bool OptionParser::is_set(char short_name) const
{
    const Option_ptr option = find_option(short_name);
    return option && option->is_set();
}


inline void OptionParser::set_strict(bool strict)
{
    strict_ = strict;
}


inline bool OptionParser::strict() const
{
    return strict_;
}


inline void OptionParser::add_unknown(const std::string& arg, const std::string& name, OptionName what_name)
{
    if (strict_)
        throw invalid_option(nullptr, invalid_option::Error::unknown_option, what_name, name, "unknown option: '" + name + "'");
    unknown_options_.push_back(arg);
}


inline bool OptionParser::parse(const std::string& ini_filename)
{
    std::ifstream file(ini_filename.c_str());
    if (!file.is_open())
        return false;
    std::string line;

    auto trim = [](std::string& s) {
        s.erase(s.begin(), std::find_if(s.begin(), s.end(), [](char ch) { return std::isspace(static_cast<unsigned char>(ch)) == 0; }));
        s.erase(std::find_if(s.rbegin(), s.rend(), [](char ch) { return std::isspace(static_cast<unsigned char>(ch)) == 0; }).base(), s.end());
        return s;
    };

    auto trim_copy = [trim](const std::string& s) {
        std::string copy(s);
        return trim(copy);
    };

    auto split = [trim_copy](const std::string& s) -> std::pair<std::string, std::string> {
        size_t pos = s.find('=');
        if (pos == std::string::npos)
            return {"", ""};
        return {trim_copy(s.substr(0, pos)), trim_copy(s.substr(pos + 1, std::string::npos))};
    };

    std::string section;
    while (std::getline(file, line))
    {
        trim(line);
        if (line.empty())
            continue;
        if (line.front() == '#')
            continue;

        if ((line.front() == '[') && (line.back() == ']'))
        {
            section = trim_copy(line.substr(1, line.size() - 2));
            continue;
        }
        auto key_value = split(line);
        if (key_value.first.empty())
        {
            add_unknown(line, line, OptionName::unspecified);
            continue;
        }

        std::string key = section.empty() ? key_value.first : section + "." + key_value.first;
        Option_ptr option = find_option(key);
        if (option && (option->attribute() == Attribute::inactive))
            option = nullptr;

        if (option)
            option->parse_ini(key_value.second.c_str());
        else
            add_unknown(key, key, OptionName::long_name);
    }
    return !file.bad();
}

inline void OptionParser::parse(int argc, const char* const argv[], int start_index)
{
    for (int n = start_index; n < argc; ++n)
    {
        const std::string arg(argv[n]);
        if (arg == "--")
        {
            /// from here on only non opt args
            for (int m = n + 1; m < argc; ++m)
                non_option_args_.emplace_back(argv[m]);
            break;
        }
        else if (arg.find("--") == 0)
        {
            /// long option arg
            std::string opt = arg.substr(2);
            std::string optarg;
            size_t equalIdx = opt.find('=');
            if (equalIdx != std::string::npos)
            {
                optarg = opt.substr(equalIdx + 1);
                opt.resize(equalIdx);
            }

            Option_ptr option = find_option(opt);
            if (option && (option->attribute() == Attribute::inactive))
                option = nullptr;
            if (option)
            {
                if (option->argument_type() == Argument::no)
                {
                    if (equalIdx != std::string::npos)
                        option = nullptr;
                }
                else if (option->argument_type() == Argument::required)
                {
                    if ((equalIdx == std::string::npos) && (n < argc - 1))
                        optarg = argv[++n];
                }
            }

            if (option)
                option->parse(OptionName::long_name, optarg.c_str());
            else
                add_unknown(arg, arg, OptionName::long_name);
        }
        else if ((arg.size() > 1) && (arg[0] == '-'))
        {
            /// short option arg
            std::string opt = arg.substr(1);
            bool unknown = false;
            for (size_t m = 0; m < opt.size(); ++m)
            {
                char c = opt[m];
                std::string optarg;

                Option_ptr option = find_option(c);
                if (option && (option->attribute() == Attribute::inactive))
                    option = nullptr;
                if (option)
                {
                    if (option->argument_type() == Argument::required)
                    {
                        /// use the rest of the current argument as optarg
                        optarg = opt.substr(m + 1);
                        /// or the next arg
                        if (optarg.empty() && n < argc - 1)
                            optarg = argv[++n];
                        m = opt.size();
                    }
                    else if (option->argument_type() == Argument::optional)
                    {
                        /// use the rest of the current argument as optarg
                        optarg = opt.substr(m + 1);
                        m = opt.size();
                    }
                }

                if (option)
                    option->parse(OptionName::short_name, optarg.c_str());
                else
                {
                    if (strict_)
                        add_unknown(arg, std::string("-") + c, OptionName::short_name);
                    unknown = true;
                }
            }
            if (unknown)
                unknown_options_.push_back(arg);
        }
        else
        {
            non_option_args_.push_back(arg);
        }
    }

    for (auto& opt : options_)
    {
        if ((opt->attribute() == Attribute::required) && !opt->is_set())
        {
            std::string option = opt->long_name().empty() ? std::string(1, opt->short_name()) : opt->long_name();
            throw invalid_option(opt.get(), invalid_option::Error::missing_option, "option \"" + option + "\" is required");
        }
    }
}


inline void OptionParser::reset()
{
    unknown_options_.clear();
    non_option_args_.clear();
    for (auto& opt : options_)
        opt->clear();
}


inline std::string OptionParser::help(const Attribute& max_attribute) const
{
    ConsoleOptionPrinter option_printer(this);
    return option_printer.print(max_attribute);
}



/// ConsoleOptionPrinter implementation /////////////////////////////////

inline ConsoleOptionPrinter::ConsoleOptionPrinter(const OptionParser* option_parser) : OptionPrinter(option_parser)
{
}


inline std::string ConsoleOptionPrinter::to_string(Option_ptr option) const
{
    std::stringstream line;
    if (option->short_name() != 0)
    {
        line << "  -" << option->short_name();
        if (!option->long_name().empty())
            line << ", ";
    }
    else
        line << "  ";
    if (!option->long_name().empty())
        line << "--" << option->long_name();

    if (option->argument_type() == Argument::required)
    {
        line << " arg";
        std::stringstream defaultStr;
        if (option->get_default(defaultStr))
        {
            if (!defaultStr.str().empty())
                line << " (=" << defaultStr.str() << ")";
        }
    }
    else if (option->argument_type() == Argument::optional)
    {
        std::stringstream defaultStr;
        if (option->get_default(defaultStr))
            line << " [=arg(=" << defaultStr.str() << ")]";
    }

    return line.str();
}


inline std::string ConsoleOptionPrinter::print(const Attribute& max_attribute) const
{
    if (option_parser_ == nullptr)
        return "";

    if (max_attribute < Attribute::optional)
        throw std::invalid_argument("attribute must be 'optional', 'advanced', or 'expert'");

    std::stringstream s;
    if (!option_parser_->description().empty())
        s << option_parser_->description() << ":\n";

    size_t optionRightMargin(20);
    const size_t maxDescriptionLeftMargin(40);
    //	const size_t descriptionRightMargin(80);

    for (const auto& option : option_parser_->options())
        if ((option->attribute() > Attribute::hidden) && (option->attribute() <= max_attribute))
            optionRightMargin = std::max(optionRightMargin, to_string(option).size() + 2);
    optionRightMargin = std::min(maxDescriptionLeftMargin - 2, optionRightMargin);

    for (const auto& option : option_parser_->options())
    {
        if ((option->attribute() <= Attribute::hidden) || (option->attribute() > max_attribute))
            continue;
        std::string optionStr = to_string(option);
        if (optionStr.size() < optionRightMargin)
            optionStr.resize(optionRightMargin, ' ');
        else
            optionStr += "\n" + std::string(optionRightMargin, ' ');
        s << optionStr;

        std::string line;
        std::vector<std::string> lines;
        std::stringstream description(option->description());
        while (std::getline(description, line, '\n'))
            lines.push_back(line);

        std::string empty(optionRightMargin, ' ');
        for (size_t n = 0; n < lines.size(); ++n)
        {
            if (n > 0)
                s << "\n" << empty;
            s << lines[n];
        }
        s << "\n";
    }

    return s.str();
}



/// GroffOptionPrinter implementation /////////////////////////////////

inline GroffOptionPrinter::GroffOptionPrinter(const OptionParser* option_parser) : OptionPrinter(option_parser)
{
}


inline std::string GroffOptionPrinter::escape(const std::string& text)
{
    std::string result;
    bool line_start = true;
    for (char c : text)
    {
        if (line_start && ((c == '.') || (c == '\'')))
            result += "\\&"; // not a request
        if (c == '\\')
            result += "\\e";
        else if (c == '-')
            result += "\\-";
        else
            result += c;
        line_start = (c == '\n');
    }
    return result;
}


inline std::string GroffOptionPrinter::to_string(Option_ptr option) const
{
    std::stringstream line;
    if (option->short_name() != 0)
    {
        line << "-" << option->short_name();
        if (!option->long_name().empty())
            line << ", ";
    }
    if (!option->long_name().empty())
        line << "--" << option->long_name();

    if (option->argument_type() == Argument::required)
    {
        line << " arg";
        std::stringstream defaultStr;
        if (option->get_default(defaultStr))
        {
            if (!defaultStr.str().empty())
                line << " (=" << defaultStr.str() << ")";
        }
    }
    else if (option->argument_type() == Argument::optional)
    {
        std::stringstream defaultStr;
        if (option->get_default(defaultStr))
            line << " [=arg(=" << defaultStr.str() << ")]";
    }

    return line.str();
}


inline std::string GroffOptionPrinter::print(const Attribute& max_attribute) const
{
    if (option_parser_ == nullptr)
        return "";

    if (max_attribute < Attribute::optional)
        throw std::invalid_argument("attribute must be 'optional', 'advanced', or 'expert'");

    std::stringstream s;
    if (!option_parser_->description().empty())
        s << ".SS " << escape(option_parser_->description()) << ":\n";

    for (const auto& option : option_parser_->options())
    {
        if ((option->attribute() <= Attribute::hidden) || (option->attribute() > max_attribute))
            continue;
        s << ".TP\n\\fB" << escape(to_string(option)) << "\\fR\n";
        if (!option->description().empty())
            s << escape(option->description()) << "\n";
    }

    return s.str();
}



/// BashCompletionOptionPrinter implementation /////////////////////////////////

inline BashCompletionOptionPrinter::BashCompletionOptionPrinter(const OptionParser* option_parser, std::string program_name)
    : OptionPrinter(option_parser), program_name_(std::move(program_name))
{
}


inline std::string BashCompletionOptionPrinter::print(const Attribute& max_attribute) const
{
    if (option_parser_ == nullptr)
        return "";

    std::stringstream s;
    s << "_" << program_name_ << "()\n";
    s << R"({
	local cur prev opts
	COMPREPLY=()
	cur="${COMP_WORDS[COMP_CWORD]}"
	prev="${COMP_WORDS[COMP_CWORD-1]}"
	opts=")";

    for (const auto& option : option_parser_->options())
    {
        if ((option->attribute() > Attribute::hidden) && (option->attribute() <= max_attribute))
        {
            if (option->short_name() != 0)
                s << "-" << option->short_name() << " ";
            if (!option->long_name().empty())
                s << "--" << option->long_name() << " ";
        }
    }

    s << R"("
	if [[ ${cur} == -* ]] ; then
		COMPREPLY=( $(compgen -W "${opts}" -- ${cur}) )
		return 0
	fi
}
complete -F )";
    s << "_" << program_name_ << " " << program_name_ << "\n";

    return s.str();
}



/// @endcond


/// Write the help message of an OptionParser, the same as help()
/// @param out the stream to write to
/// @param op the OptionParser
/// @return the stream
static inline std::ostream& operator<<(std::ostream& out, const OptionParser& op)
{
    return out << op.help();
}


} // namespace popl


#endif // POPL_HPP
