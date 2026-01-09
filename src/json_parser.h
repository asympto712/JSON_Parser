#pragma once

#include <string>
#include <sstream>
#include <iostream>
#include <fstream>
#include <vector>
#include <variant>
#include <map>
#include <exception>
#include <format>
#include <concepts>

struct JsonValue;
typedef std::map<std::string, JsonValue> JsonObject;
typedef std::vector<JsonValue> JsonArray;

// type to represent parse result. nullptr is for indicating a parse failure.
typedef std::variant<JsonArray, JsonObject, std::nullptr_t> ParseResult;

// helper to indicate the parse result type.
// return 1 if the parsing yielded JSON Object,
// return 2 if the parsing yielded JSON Array,
// return 3 if the parsing failed,
// return 0 if it could not determine the result type.
int declareParseResult(ParseResult& pr);

struct JsonValue: std::variant<
  std::nullptr_t,
  bool,
  int,
  float,
  std::string,
  JsonArray,
  JsonObject
> {
  using variant::variant;
};



using literalVariant = std::variant<
  std::nullptr_t,
  bool,
  int,
  float,
  std::string
>;

struct ParseError;
struct NoTrailingComma;
struct NoColonAfterKey;
struct UnexpectedEOF;
struct ExtractionFailure;
struct UnrecoverableError;
struct UnrecognizableBoolean;

// parse a given .json file and return the result
ParseResult parse_file(std::string filename);

// parse the input stream and store the result to the second argument.
// return 0 on success, 1 on failure.
int parseJson(std::istream& is, ParseResult& pr);

// parse the input stream from a .json file to create a json object or array.
ParseResult parseJson(std::istream&);

bool indicateData(char c);
class Parser
{
  public:

    // assuming the stream ahead is ws + quoted string,
    // read and return the quoted string.
    // use std::quoted
    std::string readStr() ;

    // assuming the current token is the starting quotation mark,
    // read until the trailing quotation mark
    // not using std::quoted.
    std::string readStr(int) ;

    // assuming the current token is the starting quotation mark,
    // read the key, and discard the next colon.
    // Throws error when the next non-ws character after the key is not colon
    std::string readKey() ;

    // overloaded version of readKey that stores the read key in the argument
    // and returns 0 on success, 1 on failure.
    int readKey(std::string& key);

    // attempts to read the following JsonValue.
    // when the first non-ws character encountered does not
    // indicate any of the valid JsonValue, throws an error
    JsonValue readValue() ;

    // overloaded version of readValue that stores the read JsonValue in the argument
    // and returns 0 on success, 1 on failure 
    int readValue(JsonValue& value);

    // reads the next key-value pair and stores in the arg
    // Returns 0 if both key and value were read successfully
    // returns 1 if not.
    // If it fails to read, throws an error
    int readKeyValuePair(std::string& key, JsonValue& value);

    // attempts to read the following JsonObject.
    // requires that the first non-ws character is { (left curly bracket),
    // and the key value pairs are enclosed with corresponding } (right curly bracket)
    // Each key-value pair must be followed by a comma, except last one.
    // If any of the requirements are violated, throws an error
    JsonObject readObject() ;


    JsonArray readArray() ;

    // assuming the first char of the next token is 't' or 'f',
    // read the next token as a boolean.
    // throws error on failure
    bool readBoolean();

    // store the next character
    bool get(char& c)
    {
      m_is.get(c);
      return m_is.good();
    }

    // put back the character that was just read.
    bool unget()
    {
      m_is.unget();
      return m_is.good();
    }

    // read the next literal value (numerical value, string, boolean, or null)
    // If the first non-ws character is the double quotation mark ('"'),
    // then reads until the trailing '"'.
    // If not, read until one of the followings is encountered:
    // 1. '}'
    // 2. ']'
    // 3. ','
    std::string extractLiteral();

    // Parse the extracted literal value
    literalVariant parseLiteral(std::string s);

    Parser(std::istream& is): m_is{is} {}
    ~Parser() noexcept = default;

  private:
    std::istream& m_is;
    // wrapper around std::getline function.
    // Read one of the followings happens:
    // 1.EOF is reached (eofbit is set)
    // 2.string max size is reached (failbit is set)
    // 3.delim is reached (delim is discarded but not appended to str)
    std::istream& getline(std::string& str, char delim) 
    {
      return std::getline(m_is, str, delim);
    }

    // ===========================
    // TODO: a token should mean one meaningful object like an integer.
    // then perhaps the naming should be changed.

    // store the next token to a char.
    // throw exception on operation failure or EOF was reached.
    template <typename T>
    requires std::integral<T> || std::floating_point<T> || std::same_as<T, std::string> || std::same_as<T, bool>
    void nextToken(T& t);

    template <typename T>
    requires std::integral<T> || std::floating_point<T> || std::same_as<T, std::string> || std::same_as<T, bool>
    T nextToken();
    // ==================================

    // skip any whitespace characters between the current position and the next meaningful token
    void skipWs()
    {
      m_is >> std::ws;
    }
    // peek the next character (but don't move the current position)
    char peek() const {return m_is.peek();}
    // change the position by specified amount relative to the current position (same as calling seekg(, cur) on the underlying input stream)
    void seekg(std::streampos n) { m_is.seekg(n, m_is.cur); }
    // check if EOF was reached
    bool eof() { return m_is.eof();}
    // check if the last operation was successful
    bool isSuccessful();
    // when the last operation is known to be unsuccessful,
    // call this function to throw appropriate errors
    void onFailure();
};

// in-place trimming of string from both side
std::string trimWs(std::string s);

// Custom Error base class.
// One instance of the error should only focus on one error message,
// along with some supplementary information (such as line number)
// Concrete error types should be derived from this class,
// or, in case of a rare error case,
// it can also be directly used as an one-off error type
struct ParseError: public std::exception
{
  size_t m_line{};
  std::string m_msg{};
  const char* what() const noexcept override 
  {
    ParseError::formatMsg();
    return &m_msg[0];
  }
  virtual void formatMsg() const { return; }
  void setLine(size_t line)
  {
    m_line = line;
  }
  // swap the internal message with the argument given.
  // The string whose reference was passed will be empty
  void setMsg(std::string& newMsg)
  {
    std::swap(m_msg, newMsg);
  }
  // append the new error message
  void appendMsg(std::string& newMsg)
  {
    m_msg += newMsg;
  }
  ParseError() = default;
  explicit ParseError(std::string& s)
  {
    setMsg(s);
  }
  explicit ParseError(size_t line): m_line{line} {}
  explicit ParseError(std::string& s, size_t line): m_line{line}
  {
    setMsg(s);
  }
};

inline constexpr auto displayLineNum{[](size_t line) {
  return line != -1 ? std::to_string(line) : "unknown";
}};

struct NoTrailingComma: public ParseError
{
  void formatMsg() 
  {
    m_msg = std::format("line {}: no trailing comma after value", displayLineNum(m_line));
  }
};

struct NoColonAfterKey: public ParseError
{
  void formatMsg() 
  {
    m_msg = std::format("line {}: no trailing colon after key", displayLineNum(m_line));
  }
};

struct UnexpectedEOF: public ParseError
{
  void formatMsg()
  {
    m_msg = std::format("line {}: unexpected EOF", displayLineNum(m_line));
  }
};

struct ExtractionFailure: public ParseError
{
  void formatMsg()
  {
    m_msg = std::format("line {}: character extraction operation failure", displayLineNum(m_line));
  }
};

struct UnrecoverableError: public ParseError
{
  void formatMsg()
  {
    m_msg = std::format("line {}: while parsing, an critical failure has happened. This is probably due to some device side malfunction", displayLineNum(m_line));
  }
};

struct UnrecognizableBoolean: public ParseError
{
  void formatMsg()
  {
    m_msg = std::format("line {}: expected boolean but it was neither 'true' nor 'false'", displayLineNum(m_line));
  }
};

struct InvalidNumericalValue: public ParseError
{
  void formatMsg()
  {
    m_msg = std::format("line {}: invalid numerical value encountered", displayLineNum(m_line));
  }
};

struct UnrecognizableJsonObject: public ParseError
{
  void formatMsg()
  {
    m_msg = std::format("line {}: expected Json Object but ", displayLineNum(m_line));
  }
};

struct UnknownLiteral: public ParseError
{
  void formatMsg()
  {
    m_msg = std::format("line {}: unknown literal value encountered", displayLineNum(m_line));
  }
};

struct EmptyKey: public ParseError
{
  void formatMsg()
  {
    m_msg = std::format("line {}: empty key", displayLineNum(m_line));
  }
};

struct UnexpectedTokenAfterKV: public ParseError
{
  char m_token;
  void formatMsg()
  {
    m_msg = std::format("line {}: encountered unexpected token {} after key-value pair", displayLineNum(m_line), m_token);
  }
  UnexpectedTokenAfterKV(char _token): m_token{_token}, ParseError() {}
  UnexpectedTokenAfterKV(size_t _line, char _token): m_token{_token}, ParseError(_line) {}
};

struct UnexpectedTokenAfterV: public ParseError
{
  char m_token;
  void formatMsg()
  {
    m_msg = std::format("line {}: while parsing JSON Array, encountered unexpected token {} after value", displayLineNum(m_line), m_token);
  }
  UnexpectedTokenAfterV(char _token): m_token{_token}, ParseError() {}
  UnexpectedTokenAfterV(size_t _line, char _token): m_token{_token}, ParseError(_line) {}
};

// empty object is allowed in JSON
// struct EmptyObject: public ParseError
// {
//   void formatMsg()
//   {
//     m_msg = std::format("line {}: detected empty JSON Object", displayLineNum(m_line));
//   }
// };

// empty array is allowed in JSON
// struct EmptyArray: public ParseError
// {
//   void formatMsg()
//   {
//     m_msg = std::format("line {}: detected empty JSON Array", displayLineNum(m_line));
//   }
// };

struct DupKey: public ParseError
{
  std::string m_key;
  void formatMsg()
  {
    m_msg = std::format("line {}: duplicate key {}", displayLineNum(m_line), m_key);
  }
  DupKey(std::string _key): m_key{_key}, ParseError() {}
  DupKey(size_t _line, std::string _key): m_key{_key}, ParseError(_line) {}
};