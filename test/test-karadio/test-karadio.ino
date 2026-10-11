/***
 * @file test-karadio.ino
 * @brief Automatic tests for the KARadioCommands: the commands are executed
 * against an AudioPlayer with an in-memory AudioSource and the output is
 * verified. The program exits with 0 if all tests pass. Run with ctest.
 * @author Phil Schatzmann
 * @copyright GPLv3
 */
#include <stdlib.h>
#include <string>

#include "AudioTools.h"
#include "Commands/KARadioCommands.h"
#include "TinySerialServer.h"

/// AudioSource which provides a fixed list of names with empty streams
class TestAudioSource : public AudioSource {
 public:
  bool begin() override { return true; }
  Stream* nextStream(int offset) override {
    return selectStream(current_index + offset);
  }
  Stream* selectStream(int index) override {
    if (index < 0 || index >= count) return nullptr;
    current_index = index;
    return &stream;
  }
  Stream* selectStream(const char* path) override { return nullptr; }
  int index() override { return current_index; }
  const char* toStr() override { return names[current_index]; }

 protected:
  static constexpr int count = 3;
  const char* names[count] = {"/music/a.mp3", "/music/b.mp3",
                              "http://radio.com:8000/stream"};
  int current_index = 0;
  NullStream stream;
};

/// Print which collects the output in a string
class CapturePrint : public Print {
 public:
  size_t write(uint8_t c) override {
    text += (char)c;
    return 1;
  }
  std::string text;
};

/// Server which provides access to the command processing
class TestServer : public TinySerialServer {
 public:
  TestServer() { addCommand("help", cmd_help); }
  using TinySerialServer::processCommand;
};

TestAudioSource source;
NullStream out;
CopyDecoder decoder;
AudioPlayer player(source, out, decoder);
TestServer server;
KARadioCommands ka_radio(server, player);
CapturePrint result;
int failed = 0;
int passed = 0;

/// executes the command and returns the output
std::string exec(const char* cmd, bool* ok = nullptr) {
  result.text.clear();
  bool rc = server.processCommand(cmd, result);
  if (ok != nullptr) *ok = rc;
  return result.text;
}

int count(const std::string& str, const char* pattern) {
  int n = 0;
  for (size_t pos = str.find(pattern); pos != std::string::npos;
       pos = str.find(pattern, pos + 1)) {
    n++;
  }
  return n;
}

void check(bool condition, const char* name, const std::string& output) {
  if (condition) {
    passed++;
  } else {
    failed++;
    Serial.print("FAILED: ");
    Serial.println(name);
    Serial.println(output.c_str());
  }
}

bool contains(const std::string& str, const char* pattern) {
  return str.find(pattern) != std::string::npos;
}

void testPlay() {
  std::string res = exec("cli.play(\"1\")");
  check(player.isActive() && source.index() == 0, "cli.play(1) plays first",
        res);
  check(contains(res, "##CLI.PLAYING#"), "cli.play(1) reports playing", res);
  check(contains(res, "##CLI.PATHSET#: /music/a.mp3"), "cli.play(1) path",
        res);

  res = exec("cli.play(\"3\")");
  check(source.index() == 2, "cli.play(3) selects third", res);
  check(contains(res, "##CLI.PORTSET#: 8000"), "cli.play(3) port", res);
  check(contains(res, "##CLI.URLSET#: http://radio.com:8000/stream"),
        "cli.play(3) url", res);

  res = exec("cli.play(\"0\")");
  check(!player.isActive(), "cli.play(0) stops", res);
  check(contains(res, "##CLI.STOPPED#"), "cli.play(0) reports stopped", res);

  res = exec("cli.start");
  check(player.isActive(), "cli.start resumes", res);
}

void testStop() {
  std::string res = exec("cli.stop");
  check(!player.isActive(), "cli.stop stops", res);
  check(contains(res, "##CLI.STOPPED#"), "cli.stop reports stopped", res);
}

void testVolume() {
  std::string res = exec("cli.vol(\"127\")");
  check(contains(res, "##CLI.VOL#:127"), "cli.vol(127)", res);
  res = exec("cli.vol");
  check(contains(res, "##CLI.VOL#:127"), "cli.vol reports volume", res);
  res = exec("cli.vol(\"300\")");
  check(contains(res, "##CLI.VOL#:254"), "cli.vol clamps max", res);
  res = exec("cli.vol(\"-5\")");
  check(contains(res, "##CLI.VOL#:0"), "cli.vol clamps min", res);
  res = exec("cli.vol+");
  check(contains(res, "##CLI.VOL#:12"), "cli.vol+ increases", res);
  res = exec("cli.vol-");
  check(contains(res, "##CLI.VOL#:0"), "cli.vol- decreases", res);
  res = exec("cli.vol-");
  check(contains(res, "##CLI.VOL#:0"), "cli.vol- stays at 0", res);
}

void testNextPrev() {
  exec("cli.play(\"1\")");
  std::string res = exec("cli.next");
  check(source.index() == 1, "cli.next", res);
  check(contains(res, "##CLI.PATHSET#: /music/b.mp3"), "cli.next path", res);
  res = exec("cli.prev");
  check(source.index() == 0, "cli.prev", res);
}

void testInfo() {
  exec("cli.play(\"2\")");
  std::string res = exec("cli.info");
  check(contains(res, "##CLI.PLAYING#"), "cli.info playing", res);
  exec("cli.stop");
  res = exec("cli.info");
  check(contains(res, "##CLI.STOPPED#"), "cli.info stopped", res);
}

void testListFromSource() {
  exec("cli.play(\"2\")");
  std::string res = exec("cli.list");
  check(count(res, "#CLI.LISTINFO#:") == 3, "cli.list lists all", res);
  check(contains(res, "#CLI.LISTINFO#: 1, a, /music/a.mp3"),
        "cli.list first item", res);
  check(source.index() == 1, "cli.list restores index", res);

  res = exec("cli.list(\"2\")");
  check(count(res, "#CLI.LISTINFO#:") == 1 &&
            contains(res, "#CLI.LISTINFO#: 2, b, /music/b.mp3"),
        "cli.list(2) lists second", res);

  res = exec("cli.list(\"10\")");
  check(count(res, "#CLI.LISTINFO#:") == 0, "cli.list(10) out of range",
        res);

  ka_radio.setMaxInputFiles(2);
  res = exec("cli.list");
  check(count(res, "#CLI.LISTINFO#:") == 2, "cli.list max files", res);
  ka_radio.setMaxInputFiles(0);
}

void testListFromInputFiles() {
  ka_radio.addAudio("/x/one.mp3");
  ka_radio.addAudio("/x/two.mp3");
  std::string res = exec("cli.list");
  check(count(res, "#CLI.LISTINFO#:") == 2, "addAudio: list all", res);
  res = exec("cli.list(\"1\")");
  check(count(res, "#CLI.LISTINFO#:") == 1 &&
            contains(res, "#CLI.LISTINFO#: 1, one, /x/one.mp3"),
        "addAudio: cli.list(1)", res);
  res = exec("cli.list(\"2\")");
  check(contains(res, "#CLI.LISTINFO#: 2, two, /x/two.mp3"),
        "addAudio: cli.list(2)", res);
  res = exec("cli.list(\"3\")");
  check(count(res, "#CLI.LISTINFO#:") == 0, "addAudio: out of range", res);
  telnet::input_files.clear();

  ka_radio.addAudioRefs("/y/ref.mp3");
  res = exec("cli.list(\"1\")");
  check(contains(res, "#CLI.LISTINFO#: 1, ref, /y/ref.mp3"),
        "addAudioRefs: cli.list(1)", res);
  res = exec("cli.list(\"2\")");
  check(count(res, "#CLI.LISTINFO#:") == 0, "addAudioRefs: out of range",
        res);
  telnet::input_files_refs.clear();
}

void testMisc() {
  std::string res = exec("sys.version");
  check(contains(res, "KaRadio32"), "sys.version", res);

  bool ok = true;
  res = exec("cli.unknown", &ok);
  check(!ok && contains(res, "##CMD_ERROR#"), "unknown command", res);

  // the help for cli.stop must be registered
  res = exec("help cli.stop");
  check(contains(res, ">Command: cli.stop : no parameters"), "help cli.stop",
        res);
}

void testNotInitialized() {
  // commands registered without player: must not crash
  TestServer other;
  KARadioCommands commands;
  commands.addCommands(other);
  const char* cmds[] = {"cli.play(\"1\")", "cli.start", "cli.stop",
                        "cli.vol(\"10\")", "cli.vol+", "cli.vol-",
                        "cli.list",       "cli.next",  "cli.prev",
                        "cli.info"};
  for (const char* cmd : cmds) {
    result.text.clear();
    bool ok = other.processCommand(cmd, result);
    check(!ok && contains(result.text, "##CMD_ERROR#"), cmd, result.text);
  }

  // commands without reference: must not crash
  TestServer no_ref;
  no_ref.addCommand("cli.vol+", KARadioCommands::cmd_volup);
  result.text.clear();
  check(!no_ref.processCommand("cli.vol+", result), "no reference",
        result.text);
}

void setup() {
  Serial.begin(115200);
  AudioToolsLogger.begin(Serial, AudioToolsLogLevel::Error);
  TinyTelnetLogger.begin(Serial, TinyTelnetLogLevel::Error);

  player.setAutoFade(false);
  player.begin();
  server.begin();

  testPlay();
  testStop();
  testVolume();
  testNextPrev();
  testInfo();
  testListFromSource();
  testListFromInputFiles();
  testMisc();
  testNotInitialized();

  Serial.print("passed: ");
  Serial.print(passed);
  Serial.print(", failed: ");
  Serial.println(failed);
  exit(failed == 0 ? 0 : 1);
}

void loop() {}
