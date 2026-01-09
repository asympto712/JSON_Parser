#include "json_parser.h"
#include <string>

using namespace std;

int main(int argc, char* argv[])
{
  string filename;
  if (argc < 2)
  {
    cout << "Please supply the filepath" << endl;
  }
  filename = argv[1];
  ParseResult pr{parse_file(filename)};
  switch (declareParseResult(pr))
  {
    case 1:
      cout << "Parsed a JSON Object!\n";
      break;
    case 2:
      cout << "Parsed a JSON Array!\n";
      break;
    case 3:
      cout << "Failed to parse! \n";
      break;
    default:
      cout << "Could not determine the parse result. This is likely due to a bug\n";
      break;
  }
}
