/***
 * @file test-server.ino
 * @brief Automatic tests for the TinySerialServer: reading of lines, command
 * parsing and help. The program exits with 0 if all tests pass. Run with
 * ctest.
 * @author Phil Schatzmann
 * @copyright GPLv3
 */
#include <stdlib.h>
#include <string>

#include "TinySerialServer.h"
#include "TinyTelnetServer.h"

/// Stream which provides the input from a string and collects the output
class TestStream : public Stream {
 public:
  TestStream() { setTimeout(10); }
  void setInput(const char* str) {
    input = str;
    pos = 0;
    output.clear();
  }
  int available() override { return input.size() - pos; }
  int read() override { return pos < input.size() ? input[pos++] : -1; }
  int peek() override { return pos < input.size() ? input[pos] : -1; }
  size_t write(uint8_t c) override {
    output += (char)c;
    return 1;
  }
  std::string input;
  std::string output;
  size_t pos = 0;
};

/// Server which provides access to the help command
class TestServer : public TinySerialServer {
 public:
  TestServer(Stream& stream) : TinySerialServer(stream) {
    addCommand("help", cmd_help);
  }
};

TestStream stream;
TestServer server(stream);
std::string last_cmd;
std::string last_parameters;
int failed = 0;
int passed = 0;

/// records the command and parameters as "cmd:par1|par2|"
bool cmd_record(telnet::Str& cmd, telnet::Vector<telnet::Str> parameters,
                Print& out, TinySerialServer* self) {
  last_cmd = cmd.c_str();
  last_parameters.clear();
  for (auto& par : parameters) {
    last_parameters += par.c_str();
    last_parameters += "|";
  }
  out.println(">ok");
  return true;
}

/// processes the input and returns the result of processCommand()
bool exec(const char* input) {
  last_cmd.clear();
  last_parameters.clear();
  stream.setInput(input);
  return server.processCommand();
}

void check(bool condition, const char* name) {
  if (condition) {
    passed++;
  } else {
    failed++;
    Serial.print("FAILED: ");
    Serial.println(name);
    Serial.print("  cmd: '");
    Serial.print(last_cmd.c_str());
    Serial.print("' parameters: '");
    Serial.print(last_parameters.c_str());
    Serial.print("' output: '");
    Serial.print(stream.output.c_str());
    Serial.println("'");
  }
}

bool contains(const std::string& str, const char* pattern) {
  return str.find(pattern) != std::string::npos;
}

void testReadLine() {
  check(exec("rec\n") && last_cmd == "rec", "LF line ending");
  check(exec("rec\r\n") && last_cmd == "rec", "CRLF line ending");
  check(exec("rec") && last_cmd == "rec", "no line ending");
  check(!exec("") && stream.output.empty(), "no input");
  check(exec("rec a\nrec b\n") && last_parameters == "a|", "first line only");
}

void testParse() {
  check(exec("rec a b\n") && last_parameters == "a|b|", "space parameters");
  check(exec("rec(\"a\")\n") && last_parameters == "a|", "function parameter");
  check(exec("rec 'a b' c\n") && last_parameters == "a b|c|",
        "quoted parameter");
  check(exec("rec(a,b)\n") && last_parameters == "a|b|", "comma parameters");
  check(exec("rec(a, b ,c)\n") && last_parameters == "a|b|c|",
        "comma parameters with spaces");
  check(exec("rec(\"a\",\"b c\")\n") && last_parameters == "a|b c|",
        "quoted comma parameters");
  check(exec("rec(a,,b)\n") && last_parameters == "a||b|",
        "empty comma parameter");
  check(exec("rec a b   \n") && last_parameters == "a|b|",
        "trailing spaces");
  check(exec("REC\n") && last_cmd == "REC", "ignore case");
  check(!exec("unknown\n") && contains(stream.output, "Invalid command"),
        "unknown command");
}

void testHelp() {
  exec("help\n");
  check(contains(stream.output, "rec"), "help lists commands");
  exec("help rec\n");
  check(contains(stream.output, ">Command: rec : record"), "help command");
  exec("help help\n");
  check(contains(stream.output, ">Command: help: No help available"),
        "help without text");
  exec("help unknown\n");
  check(contains(stream.output, ">Command: unknown: Unknown command"),
        "help unknown command");
}

void testStr() {
  telnet::Str str("  abc   ");
  str.trim();
  check(str == "abc" && str.length() == 3, "Str trim");
  telnet::Str spaces("   ");
  spaces.trim();
  check(spaces.isEmpty(), "Str trim only spaces");
  telnet::Str minus("-");
  check(!(minus == "-r") && minus != "-r" && minus == "-", "Str ==");
  telnet::Str empty;
  check(empty == "" && !empty.equals("a") && !empty.startsWith("a"),
        "empty Str compare");
  telnet::Str decode("a%20b+c");
  decode.urlDecode();
  check(decode == "a b c", "Str urlDecode");
  telnet::Str encode("a b/");
  encode.urlEncode();
  check(encode == "a+b%2F" && encode.length() == 6, "Str urlEncode");
  telnet::Str add;
  add.add('x');
  add.add('y');
  check(add == "xy", "Str add char");
  telnet::Str ends("ab");
  check(!ends.endsWith("xyzab") && ends.endsWith("b"), "Str endsWith");
  telnet::Str number("1.25");
  check(number.numberOfDecimals() == 2, "Str numberOfDecimals");
  telnet::Str insert("ac");
  insert.insert(1, "b");
  check(insert == "abc" && insert.length() == 3, "Str insert");
  telnet::Str moved("abc");
  telnet::Str target(std::move(moved));
  check(target == "abc" && moved.isEmpty(), "Str move");
}

void testVector() {
  telnet::Vector<int> vector;
  vector.push_back(2);
  vector.push_front(1);
  vector.push_back(3);
  check(vector.size() == 3 && vector[0] == 1 && vector[1] == 2 &&
            vector[2] == 3,
        "Vector push_front");
  check((vector.begin() + 2).pos() == 2 && *(vector.begin() + 2) == 3,
        "Vector iterator +");
  telnet::Vector<telnet::Str> strings;
  strings.push_back(telnet::Str("a"));
  strings.push_back(telnet::Str("b"));
  telnet::Vector<telnet::Str> copy(strings);
  strings.reset();
  check(copy.size() == 2 && copy[1] == "b" && strings.size() == 0,
        "Vector of Str copy and reset");
}

/// Client which provides the input from a string and collects the output
class TestClient : public TestStream {
 public:
  bool connected() { return true; }
  void stop() {}
};

/// Server which never accepts a client
class TestNoServer {
 public:
  void begin() {}
  TestClient accept() { return TestClient(); }
};

/// Telnet server which provides access to the telnet command processing
class TestTelnetServer : public TinyTelnetServer<TestNoServer, TestClient> {
 public:
  TestTelnetServer(TestNoServer& server) : TinyTelnetServer(server) {}
  using TinyTelnetServer::parseTelnetCommands;
};

void testTelnet() {
  TestNoServer no_server;
  TestTelnetServer telnet_server(no_server);
  TestClient client;
  // IAC DO SUPPRESS_GA -> IAC WILL SUPPRESS_GA
  char will[] = {(char)255, (char)253, 3, 'l', 's'};
  int start = telnet_server.parseTelnetCommands(will, sizeof(will), client);
  check(start == 3 && client.output == std::string("\xff\xfb\x03"),
        "telnet DO");
  // subnegotiation with more then 1 byte: IAC SB NAWS 0 80 0 24 IAC SE
  char sb[] = {(char)255, (char)250, 31, 0, 80, 0, 24, (char)255, (char)240,
               'l', 's'};
  client.output.clear();
  start = telnet_server.parseTelnetCommands(sb, sizeof(sb), client);
  check(start == 9, "telnet subnegotiation");
  // incomplete command must not read past the end
  char partial[] = {(char)255, (char)250, 34, 1};
  start = telnet_server.parseTelnetCommands(partial, sizeof(partial), client);
  check(start == 4, "telnet incomplete subnegotiation");
}

void setup() {
  Serial.begin(115200);
  TinyTelnetLogger.begin(Serial, TinyTelnetLogLevel::Warning);
  server.addCommand("rec", cmd_record, ": record");
  server.begin();

  testReadLine();
  testParse();
  testHelp();
  testStr();
  testVector();
  testTelnet();

  Serial.print("passed: ");
  Serial.print(passed);
  Serial.print(", failed: ");
  Serial.println(failed);
  exit(failed == 0 ? 0 : 1);
}

void loop() {}
