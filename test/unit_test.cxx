#include "gtest/gtest.h"
#include "../src/json_parser.h"
#include <string>
#include <sstream>
#include <iostream>

Parser CreateParserFromStr(const char* s, std::stringstream& ss)
{
  ss << s;
  Parser parser(ss);
  return parser;
}

TEST(FileParse, Base)
{
  std::string filepath{"./test/test_json.json"};
  ParseResult pr{parse_file(filepath)};
  EXPECT_EQ(declareParseResult(pr), 1);
}

TEST(ReadKeyValue, Base)
{
  std::string s{R"("name" : "Jane Doe")"};
  std::stringstream ss;
  ss << s;
  Parser parser(ss);
  std::string key;
  JsonValue value;
  EXPECT_EQ(parser.readKeyValuePair(key, value), 0);
  EXPECT_EQ(key, "name");
  EXPECT_EQ(std::get<std::string>(value), "Jane Doe");
}

TEST(StrParse, Base)
{
  std::string s = "\"hello world!\"";
  std::stringstream ss;
  ss << s;
  Parser parser(ss);
  std::string result = parser.readStr();
  EXPECT_EQ(result, "hello world!");
}

TEST(StrParse, Case1)
{
  std::string s = "\"hello\\\" world! \"";
  std::stringstream ss;
  ss << s;
  Parser parser(ss);
  std::string result = parser.readStr();
  EXPECT_EQ(result, "hello\" world! ");
}

TEST(StrTrim, Base)
{
  std::string s = "  age  ";
  std::string res = trimWs(s);
  EXPECT_EQ(res, "age");
}

TEST(StrTrim, Special)
{
  std::string s = "  age  ";
  std::size_t b = s.find_first_not_of(" \n\t\r");
  std::size_t e = s.find_last_not_of(" \n\t\r");
  EXPECT_EQ(b, 2);
  EXPECT_EQ(e, 4);
}

TEST(ReadKey, Base)
{
  std::stringstream ss;
  Parser p = CreateParserFromStr("\"age \": 1", ss);
  std::string res = p.readKey();
  EXPECT_EQ(res, "age ");
}

TEST(ReadKey, Err1)
{
  std::stringstream ss;
  Parser p = CreateParserFromStr("\"age \"; 32", ss);
  EXPECT_THROW(p.readKey(), NoColonAfterKey);
}

TEST(ReadBoolean, base)
{
  std::stringstream ss;
  Parser p = CreateParserFromStr("  true false  true  trrue fa.lse]", ss);
  EXPECT_TRUE(p.readBoolean());
  EXPECT_FALSE(p.readBoolean());
  EXPECT_TRUE(p.readBoolean());
  EXPECT_THROW(p.readBoolean(), UnrecognizableBoolean);
}

TEST(ReadValue, base)
{
  std::stringstream ss;
  char c;
  JsonValue value{nullptr};
  JsonValue target{nullptr};
  Parser p = CreateParserFromStr(" 12 , true} null] \"hello\", 3.1415 ,", ss);

  value = p.readValue();
  target = 12;
  p.get(c);
  EXPECT_EQ(value, target);

  value = p.readValue();
  target = true;
  p.get(c);
  EXPECT_EQ(value, target);

  value = p.readValue();
  target = nullptr;
  p.get(c);
  EXPECT_EQ(value, target);

  value = p.readValue();
  target = "hello";
  p.get(c);
  EXPECT_EQ(value, target);

  value = p.readValue();
  target = 3.1415f;
  p.get(c);
  EXPECT_EQ(value, target);
}

TEST(IStreamTest, Comma)
{
  std::stringstream ss{"  12345,"};
  int i;
  EXPECT_TRUE(ss >> i);
  EXPECT_EQ(i, 12345);
  char c;
  ss.get(c);
  EXPECT_EQ(c, ',');
}