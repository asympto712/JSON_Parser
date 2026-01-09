#include "json_parser.h"
#include <string>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <ranges>
#include <iterator>
#include <regex>
#include <concepts>
#include <cstring>

int declareParseResult(ParseResult& pr)
{
  if (const JsonObject* objPtr = std::get_if<JsonObject>(&pr))
    return 1;
  else if (const JsonArray* arrPtr = std::get_if<JsonArray>(&pr))
    return 2;
  else if (std::get_if<std::nullptr_t>(&pr))
    return 3;
  else return 0;
}

ParseResult parse_file(std::string filename)
{
  std::ifstream file;
  file.open(filename);
  ParseResult pr{nullptr};
  if (!file.is_open())
  {
    std::cerr << "Could not open file " << filename << std::endl;
    file.close();
    pr = nullptr;
  }
  else
  {
    parseJson(file, pr);
    file.close();
  }

  return pr;
}

int parseJson(std::istream& is, ParseResult& pr)
{
  // trim preceding ws
  is >> std::ws;

  char firstChar;
  if (is.eof())
  {
    std::cerr << "Input stream is empty. Closing..." << std::endl;
    return 1;
  }
  else if (is.bad())
  {
    std::cerr << "Input stream indicated bad bit - this typically implies some unrecoverable failure on IO side. Closing..." << std::endl;
    return 1;
  }
  is.get(firstChar);

  Parser parser{is};
  switch (firstChar)
  {
    case '{':
      parser.unget();
      pr = parser.readObject();
      break;
    case '[':
      parser.unget();
      pr = parser.readArray();
      break;
    default:
      std::cerr << "Expected '{' or '[' as the input stream's first character, but encountered " << firstChar << " Closing..." <<  std::endl;
      return 1;
      break;
  }

  return 0;

}

ParseResult parseJson(std::istream& is)
{
  ParseResult pr{nullptr};
  if (parseJson(is, pr) == 1)
  {
    pr = nullptr; // verbosely store nullptr to indicate failure
  }
  return pr;
}

JsonObject Parser::readObject() 
{
  JsonObject res;
  Parser::skipWs();
  if (char c; Parser::get(c) && c == '{')
  {

    // handle empty object
    Parser::skipWs();
    if (char nc{Parser::peek()}; nc == '}')
    {
      Parser::get(nc); // must consume this
      return res;
    }

    JsonValue value{nullptr};
    std::string key;
    while (Parser::readKeyValuePair(key, value) == 0)
    {
      if (res.contains(key))
      {
        throw DupKey(key);
        break;
      }
      res.insert(std::make_pair(key, value));

      // check the next token (should be comma or right curly bracket)
      Parser::skipWs();
      Parser::get(c);
      if ( !isSuccessful() ) onFailure();
      if (c == ',') continue;
      else if (c == '}') 
      {
        break;
      }
      else // unexpected
      {
        throw UnexpectedTokenAfterKV(c);
        break;
      }
    }
  }
  else
  {
    std::string msg{"Expected JSON object but did not find starting {"};
    throw ParseError(msg);
  }

  // this is allowed
  // if (res.size() == 0){
  //   throw EmptyObject();
  // }
  return res;
}


JsonArray Parser::readArray() 
{
  JsonArray res;
  Parser::skipWs();
  if (char c; Parser::get(c) && c == '[')
  {

    // handle empty array
    Parser::skipWs();
    if (char nc{Parser::peek()}; nc == ']')
    {
      Parser::get(nc);  // must consume ']'
      return res;
    }

    JsonValue value;
    while (Parser::readValue(value) == 0)
    {
      res.push_back(value);
      // check the next token (should be comma or right square bracket)
      Parser::skipWs();
      Parser::get(c);
      if ( !isSuccessful() ) onFailure();
      if (c == ',') continue;
      else if (c == ']') 
      {
        break;
      }
      else // unexpected
      {
        throw UnexpectedTokenAfterV(c);
        break;
      }
    }
  }
  else
  {
    std::string msg{"Expected JSON Array but did not find the starting ["};
    throw ParseError(msg);
  }

  // empty array is allowed in JSON
  // if (res.size() == 0)
  // {
  //   throw EmptyArray();
  // }
  return res;
}

bool Parser::readBoolean()
{
  bool b;
  Parser::nextToken<bool>(b);
  return b;
}

std::string Parser::readStr() 
{
  std::string s{};
  m_is >> std::quoted(s);
  return s;
}

std::string Parser::readStr(int) 
{
  std::string s;
  std::string t;
  if (m_is.peek() == '"')
  {
    m_is.seekg(1, m_is.cur);
  }
  else
  {
    throw std::runtime_error("Expected the current token to be double quotation mark");
  }

  while (true)
  {
    std::getline(m_is, t, '"');
    if (t.back() != '\\')
    {
      s += t;
      break;
    }
    else
    {
      t.pop_back();
      t.push_back('"');
      s += t;
    }
  }
  
  // handle escaped backslash
  std::string::size_type n;
  std::string::size_type offset = 0;
  while (n != std::string::npos)
  {
    n = s.find('\\', offset);
    if (s.at(n+1) == '\\')
    {
      s.erase(n);
      // now n points to the second of the consecutive backslashes
      offset = n+1;
    }
    else 
    {
      offset = n+1;
    }
  }
  return s;
}

int Parser::readKey(std::string& key)
{
  try
  {
    key = readStr();
  } catch (std::exception& e)
  {
    throw e;
    return 1;
  }
  if (key.empty())
  {
    throw EmptyKey();
    return 1;
  }
  Parser::skipWs();
  char next;
  if (Parser::get(next); next != ':')
  {
    throw NoColonAfterKey();
    return 1;
  }
  return 0;
}

std::string Parser::readKey() 
{
  std::string key{};
  Parser::readKey(key);
  return key;
}

int Parser::readValue(JsonValue& value)
{
  // skip ws
  Parser::skipWs();
  char c = Parser::peek();
  switch (c)
  {
    case '{':
    {
      JsonObject o = readObject();
      value = o;
      break;
    }
    case '[':
    {
      JsonArray a = readArray();
      value = a;
      break;
    }
    default:
    {
      auto visitor{[&value](auto& arg){
        value = arg;
      }};
      // try
      // {
      //   literalVariant literal{Parser::parseLiteral(Parser::extractLiteral())};
      //   std::visit(visitor, literal);
      // }
      // catch (std::exception& e)
      // {
      //   throw e;
      //   return 1;
      // }
      literalVariant literal{Parser::parseLiteral(Parser::extractLiteral())};
      std::visit(visitor, literal);
    }
  }
  return 0;
}

JsonValue Parser::readValue() 
{
  JsonValue value = nullptr;
  readValue(value);
  return value;
}

int Parser::readKeyValuePair(std::string& key, JsonValue& value)
{
  if (readKey(key) == 0 && readValue(value) == 0)
  {
    return 0;
  } else {
    return 1;
  }
}

std::string Parser::extractLiteral()
{
  Parser::skipWs();
  if (char c{Parser::peek()}; c == '"')
  {
    std::string s = Parser::readStr();
    std::stringstream ss{};
    ss << std::quoted(s);
    return ss.str();
  }
  else
  {
    std::string s;
    char next;
    while (m_is.get(next) && next != ',' && next != '}' && next != ']')
    {
      s += next;
    }
    if (!isSuccessful()) onFailure();
    m_is.unget(); // put back the trailing token

    // trim the trailing ws
    auto trimmed{trimWs(s)};
    return trimmed;
  }
}

literalVariant Parser::parseLiteral(std::string s)
{
  literalVariant literal{nullptr};
  // removed: this was too restrictive (e.g. no ws allowed)
  // auto quoteRegex{std::regex(R"("[0-9a-zA-Z]+")")};
  auto trueRegex{std::regex(R"(true)")};
  auto falseRegex{std::regex(R"(false)")};
  auto intRegex{std::regex(R"([0-9]+)")};
  auto floatRegex{std::regex(R"([0-9]*.[0-9]*)")};
  auto nullRegex{std::regex(R"(null)")};
  // if (std::regex_match(s, quoteRegex))
  // {
  //   std::string t;
  //   std::stringstream ss{s};
  //   ss >> std::quoted(t);
  //   literal = t;
  // }
  if (s.size() >= 2 && s.front() == '"' && s.back() == '"')
  {
    std::string t;
    std::stringstream ss{s};
    ss >> std::quoted(t);
    literal = t;
  }
  else if (std::regex_match(s, trueRegex))
  {
    literal = true;
  }
  else if (std::regex_match(s, falseRegex))
  {
    literal = false;
  }
  else if (std::regex_match(s, intRegex))
  {
    int i{std::stoi(s)};
    literal = i;
  }
  else if (std::regex_match(s, floatRegex))
  {
    float f{std::stof(s)};
    literal = f;
  }
  else if (std::regex_match(s, nullRegex))
  {
    literal = nullptr;
  }
  else
  {
    throw UnknownLiteral();
  }
  return literal;
}

template <typename T>
requires std::integral<T> || std::floating_point<T> || std::same_as<T, std::string> || std::same_as<T, bool>
void Parser::nextToken(T& t) 
{
  Parser::skipWs();
  // when it expects boolean,
  // directly analyze the characters
  if (std::is_same_v<T, bool>)
  {
    char temp[5]; // max(length("true"), length("false")) + 1 (<- '/0')
    m_is.get(temp, 5, ',');
    if (!isSuccessful()) onFailure();
    if (strcmp(temp, "true") == 0) t = true;
    else if (strcmp(temp, "fals") == 0)
    {
      if (char c; m_is.get(c) && c == 'e') t = false;
      else {
        throw UnrecognizableBoolean();
      }
    }
    else {
      throw UnrecognizableBoolean();
    }
  }
  else
  {
    // TODO: check if this is correct, especially when the value is immediately followed by comma, }, or ]
    m_is >> t;
    if (!isSuccessful()) onFailure();
  }
}

template <typename T>
requires std::integral<T> || std::floating_point<T> || std::same_as<T, std::string> || std::same_as<T, bool>
T Parser::nextToken()
{
  T t;
  nextToken<T>(t);
  return t;
}

bool Parser::isSuccessful()
{
  return (&m_is);
}

void Parser::onFailure()
{
  if (m_is.eof())
  {
    throw UnexpectedEOF();
  }
  else if (m_is.fail())
  {
    throw ExtractionFailure();
  }
  else if (m_is.bad())
  {
    throw UnrecoverableError();
  }
}

bool indicateData(char c)
{
  if (isdigit(static_cast<unsigned char>(c)))
  {
    return true;
  }
  else if (c == '"')
  {
    return true;
  }
  else if (c == '{')
  {
    return true;
  }
  else if (c == '[')
  {
    return true;
  }
  else
  {
    return false;
  }
}

std::string trimWs(std::string s)
{
  size_t begin, end;
  const char* wsPattern = " \t\r\n";
  begin = s.find_first_not_of(wsPattern);
  end = s.find_last_not_of(wsPattern);
  if (begin == std::string::npos)
  {
    return "";
  }
  return s.substr(begin, end - begin + 1);
}