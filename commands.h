// Text -> relays + state. This does NOT do speech recognition.
#pragma once
#include <string>
#include <vector>

// Relay bits: 0 Light1, 1 Light2, 2 Fan1, 3 Fan2, 4 Tube, 5 Socket1, 6 Socket2, 7 Spare
// What a name without a number means (-1 = ask to repeat)
const int BARE_LIGHT = 0, BARE_FAN = -1, BARE_SOCKET = -1;

struct Command { bool ok; int mask; bool on; };

struct WordList { const char *key; const char *words; };
static const WordList WORDS[] = {
  {"ON", "on chalu chaalu chalao chala chalado jala jalao jalado jalaa shuru start चालू ऑन आन जला जलाओ चलाओ चला शुरू"},
  {"OFF", "off band bandh bund bujha bujhao bujhado stop बंद बन्द ऑफ ऑफ़ बुझा बुझाओ"},
  {"light", "light lite batti bati bulb लाइट बत्ती बल्ब"},
  {"lights", "lights battiyan बत्तियां बत्तियाँ लाइटें लाइट्स"},
  {"fan", "fan pankha panka फैन फ़ैन पंखा"},
  {"fans", "fans pankhe फैंस पंखे"},
  {"tube", "tube tubelight ट्यूब ट्यूबलाइट"},
  {"socket", "socket plug सॉकेट साकेट प्लग"},
  {"sockets", "sockets plugs"},
  {"spare", "spare extra स्पेयर एक्स्ट्रा"},
  {"1", "1 one ek pehla pehli pahla pahli first एक वन पहला पहली"},
  {"2", "2 two dusra dusri doosra doosri second टू दूसरा दूसरी"},
  {"DO", "do दो"},
  {"ALL", "all sab saare sare sari saari sabhi everything सब सारे सारी सभी ऑल"},
  {"VERB", "kar karo kardo de dedo dijiye kijiye कर करो करदो दे दीजिए कीजिए"},
  {"FILL", "please pls plz zara jara bhai kripya the ko turn switch number wala wali ji abhi प्लीज प्लीज़ ज़रा जरा भाई कृपया को टर्न स्विच नंबर वाला वाली जी अभी द"},
  {"OUTPUT", "output आउटपुट"},
};

inline void replaceAll(std::string &s, const std::string &a, const std::string &b) {
  for (size_t p = s.find(a); p != std::string::npos; p = s.find(a, p + b.size()))
    s.replace(p, a.size(), b);
}

inline bool isNoun(const std::string &t) {
  return t == "light" || t == "lights" || t == "fan" || t == "fans" ||
         t == "socket" || t == "sockets" || t == "tube" || t == "spare";
}

inline Command parseCommand(std::string text) {
  const Command bad = {false, 0, false};
  for (char &c : text) {
    if (c >= 'A' && c <= 'Z') c += 32;
    if (std::string(".,!?;:-_'\"\t\r\n").find(c) != std::string::npos) c = ' ';
  }
  replaceAll(text, "।", " ");
  const char *joined[] = {"light", "fan", "socket"};
  for (const char *n : joined)
    for (const char *d : {"1", "2"})
      replaceAll(text, std::string(n) + d, std::string(n) + " " + d);

  std::vector<std::string> raw;
  std::string word;
  text += ' ';
  for (char c : text) {
    if (c != ' ') { word += c; continue; }
    if (word.empty()) continue;
    const char *key = nullptr;
    for (const WordList &w : WORDS) {
      std::string list = std::string(" ") + w.words + " ";
      if (list.find(" " + word + " ") != std::string::npos) { key = w.key; break; }
    }
    if (!key) return bad;               // unknown word rejects everything
    raw.push_back(key);
    word.clear();
  }
  if (raw.empty()) return bad;

  int states = 0, outputs = 0, spares = 0, tubes = 0, alls = 0;
  bool on = false;
  std::vector<std::string> nouns, nums;
  for (size_t i = 0; i < raw.size(); i++) {
    std::string t = raw[i];
    if (t == "DO") {                    // "2" after a device name, else filler
      std::string prev = i ? raw[i - 1] : "";
      std::string next = i + 1 < raw.size() ? raw[i + 1] : "";
      if (prev == "light" || prev == "fan" || prev == "socket") t = "2";
      else if (isNoun(next)) return bad;
      else t = "VERB";
    }
    if (t == "ON" || t == "OFF") { states++; on = (t == "ON"); }
    else if (t == "ALL") alls++;
    else if (t == "OUTPUT") outputs++;
    else if (t == "1" || t == "2") nums.push_back(t);
    else if (isNoun(t)) {
      if (t == "spare") spares++;
      if (t == "tube") tubes++;
      nouns.push_back(t);
    }
  }
  if (states != 1) return bad;
  if (tubes)                            // "tube light" is one device
    for (size_t i = 0; i < nouns.size(); i++)
      if (nouns[i] == "light") { nouns.erase(nouns.begin() + i); break; }
  if (outputs && !spares) return bad;
  if (alls > 1 || nums.size() > 1 || nouns.size() > 1) return bad;

  std::string noun = nouns.empty() ? "" : nouns[0];
  if (alls) {
    if (!nums.empty()) return bad;
    if (noun == "") return {true, 0xFF, on};
    if (noun == "light" || noun == "lights") return {true, 0x13, on};
    if (noun == "fan" || noun == "fans") return {true, 0x0C, on};
    if (noun == "socket" || noun == "sockets") return {true, 0x60, on};
    return bad;
  }
  if (noun == "tube" || noun == "spare") {
    if (!nums.empty()) return bad;
    return {true, noun == "tube" ? 0x10 : 0x80, on};
  }
  int first, bare;
  if (noun == "light") { first = 0; bare = BARE_LIGHT; }
  else if (noun == "fan") { first = 2; bare = BARE_FAN; }
  else if (noun == "socket") { first = 5; bare = BARE_SOCKET; }
  else return bad;
  if (!nums.empty()) return {true, 1 << (first + (nums[0] == "2")), on};
  if (bare < 0) return bad;
  return {true, 1 << bare, on};
}
