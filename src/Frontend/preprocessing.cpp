// General Preprocessor 
// vpp.cc: a small Verilog preprocessor, following the ideas in Yosys preproc.cc.
//
//   g++ -std=c++17 -Wall -o vpp vpp.cc
//   ./vpp [-DNAME[=value]] [-Idir] file.v
//
// Pipeline: source text -> tokenize() -> run() handles directives -> expand() macros

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using Tokens = std::vector<std::string>;

struct Param { std::string name; std::optional<Tokens> def; };
struct Macro { bool function = false; std::vector<Param> params; Tokens body; };

static void fail(const std::string &msg) { throw std::runtime_error(msg); }

// ---------------------------------------------------------------- 1. Tokenizer

static bool isWord(char c) { return std::isalnum((unsigned char)c) || c == '_' || c == '$'; }
static bool isComment(const std::string &s) { return s.rfind("//", 0) == 0 || s.rfind("/*", 0) == 0; }
static bool isBlank(const std::string &s) { return s == " " || isComment(s); }

static Tokens tokenize(const std::string &src)
{
	Tokens out;
	const size_t n = src.size();
	for (size_t i = 0; i < n;) {
		size_t j = i + 1;
		char c = src[i];
		if (c == ' ' || c == '\t' || c == '\r') {
			while (j < n && (src[j] == ' ' || src[j] == '\t' || src[j] == '\r')) j++;
			out.push_back(" ");
			i = j;
			continue;
		}
		if (src.compare(i, 2, "//") == 0) {
			j = std::min(src.find('\n', i), n);
		} else if (src.compare(i, 2, "/*") == 0) {
			size_t end = src.find("*/", i + 2);
			if (end == std::string::npos) fail("unterminated comment");
			j = end + 2;
		} else if (c == '"') {
			while (j < n && src[j] != '"' && src[j] != '\n') j += (src[j] == '\\') ? 2 : 1;
			if (j >= n || src[j] != '"') fail("unterminated string");
			j++;
		} else if (c == '`' || isWord(c)) {
			while (j < n && isWord(src[j])) j++;
		} else if (c == '\\') {  // escaped identifier, or a line continuation
			while (j < n && !std::isspace((unsigned char)src[j])) j++;
		}
		out.push_back(src.substr(i, j - i));
		i = j;
	}
	return out;
}

// ---------------------------------------------------------------- 2. Helpers

static void trim(Tokens &t)
{
	while (!t.empty() && isBlank(t.back())) t.pop_back();
	while (!t.empty() && isBlank(t.front())) t.erase(t.begin());
}

static std::string readName(const Tokens &t, size_t &i)
{
	while (i < t.size() && isBlank(t[i])) i++;
	if (i >= t.size() || t[i] == "\n") fail("expected a name");
	return t[i++];
}

// t[i] is "(". Split at top-level commas and leave i just past the matching ")".
static std::vector<Tokens> readList(const Tokens &t, size_t &i)
{
	std::vector<Tokens> items(1);
	int depth = 0;
	for (++i; i < t.size(); ++i) {
		const std::string &s = t[i];
		if (depth == 0 && s == ")") {
			++i;
			for (auto &item : items) trim(item);
			return items;
		}
		if (depth == 0 && s == ",") { items.emplace_back(); continue; }
		if (s == "(" || s == "[" || s == "{") depth++;
		if (s == ")" || s == "]" || s == "}") depth--;
		if (s == "\\" && i + 1 < t.size() && t[i + 1] == "\n") continue;
		items.back().push_back(s == "\n" || isComment(s) ? " " : s);
	}
	fail("missing ')'");
	return items;
}

// ---------------------------------------------------------------- 3. Preprocessor

class Preprocessor
{
public:
	std::vector<fs::path> includeDirs;

	void define(const std::string &name, const std::string &value)
	{
		macros[name] = Macro{false, {}, tokenize(value)};
	}

	std::string run(const std::string &src, const fs::path &file, int depth = 0)
	{
		// outer: is the enclosing region live?  taken: has a branch run already?
		struct Cond { bool outer, taken, active; };
		std::vector<Cond> conds;
		Tokens t = tokenize(src);
		std::string out;
		int line = 1;

		for (size_t i = 0; i < t.size();) {
			const size_t start = i;
			const std::string s = t[i++];
			const bool on = conds.empty() || conds.back().active;
			bool copied = false;

			try {
				if (s == "`ifdef" || s == "`ifndef") {
					bool yes = macros.count(readName(t, i)) == (s == "`ifdef" ? 1u : 0u);
					conds.push_back({on, on && yes, on && yes});
				} else if (s == "`elsif" || s == "`else" || s == "`endif") {
					if (conds.empty()) fail(s + " without `ifdef");
					if (s == "`endif") {
						conds.pop_back();
					} else {
						bool yes = s == "`else" || macros.count(readName(t, i)) > 0;
						Cond &c = conds.back();
						c.active = c.outer && !c.taken && yes;
						c.taken = c.taken || c.active;
					}
				} else if (!on) {
					// dead branch: drop the token
				} else if (s == "`define") {
					readDefine(t, i);
				} else if (s == "`undef") {
					macros.erase(readName(t, i));
				} else if (s == "`include") {
					out += include(readName(t, i), file, depth);
				} else if (isMacroUse(s)) {
					std::set<std::string> active;
					out += expand(s.substr(1), t, i, active);
				} else {
					out += s;
					copied = true;
				}
			} catch (const std::runtime_error &e) {
				fail(file.string() + ":" + std::to_string(line) + ": " + e.what());
			}

			// Emit the newlines we consumed, so later line numbers stay correct.
			for (size_t k = start; k < i; k++) {
				int count = std::count(t[k].begin(), t[k].end(), '\n');
				line += count;
				if (!copied) out.append(count, '\n');
			}
		}
		if (!conds.empty()) fail(file.string() + ": unterminated `ifdef");
		return out;
	}

private:
	std::map<std::string, Macro> macros;

	bool isMacroUse(const std::string &s) const
	{
		return s.size() > 1 && s[0] == '`' && macros.count(s.substr(1));
	}

	void readDefine(const Tokens &t, size_t &i)
	{
		const std::string name = readName(t, i);
		Macro m;
		if (i < t.size() && t[i] == "(") {  // no space allowed before "("
			m.function = true;
			for (Tokens &item : readList(t, i)) {
				if (item.empty()) continue;
				Param p{item[0], std::nullopt};
				auto eq = std::find(item.begin(), item.end(), "=");
				if (eq != item.end()) {
					p.def = Tokens(eq + 1, item.end());
					trim(*p.def);
				}
				m.params.push_back(p);
			}
		}
		for (; i < t.size() && t[i] != "\n"; i++) {
			if (t[i] == "\\" && i + 1 < t.size() && t[i + 1] == "\n") {
				m.body.push_back(" ");
				i++;
			} else {
				m.body.push_back(isComment(t[i]) ? " " : t[i]);
			}
		}
		trim(m.body);
		macros[name] = m;
	}

	// Expand every macro inside a token list.
	std::string substitute(const Tokens &t, std::set<std::string> &active)
	{
		std::string out;
		for (size_t i = 0; i < t.size();) {
			const std::string &s = t[i++];
			if (isMacroUse(s)) out += expand(s.substr(1), t, i, active);
			else out += s;
		}
		return out;
	}

	// Expand one macro use; i points just past the `NAME token.
	std::string expand(const std::string &name, const Tokens &t, size_t &i,
	                   std::set<std::string> &active)
	{
		if (active.count(name)) fail("recursive macro `" + name);
		const Macro m = macros.at(name);
		Tokens body = m.body;

		if (m.function) {
			size_t j = i;
			while (j < t.size() && (isBlank(t[j]) || t[j] == "\n")) j++;
			if (j >= t.size() || t[j] != "(") fail("`" + name + " needs arguments");
			std::vector<Tokens> args = readList(t, j);
			i = j;
			if (m.params.empty() && args.size() == 1 && args[0].empty()) args.clear();
			if (args.size() > m.params.size()) fail("too many arguments to `" + name);

			std::map<std::string, std::string> values;
			for (size_t k = 0; k < m.params.size(); k++) {
				const Param &p = m.params[k];
				const bool given = k < args.size();
				if (!given && !p.def) fail("missing argument " + p.name + " of `" + name);
				const bool useDefault = p.def && (!given || args[k].empty());
				// Arguments are expanded first, so `MAX(`MAX(a,b),c) is not "recursion".
				values[p.name] = substitute(useDefault ? *p.def : args[k], active);
			}
			for (std::string &s : body)
				if (values.count(s)) s = values[s];
		}

		active.insert(name);
		std::string out = substitute(body, active);
		active.erase(name);
		return out;
	}

	std::string include(const std::string &quoted, const fs::path &from, int depth)
	{
		if (quoted.size() < 2 || quoted.front() != '"') fail("`include needs a quoted file name");
		if (depth >= 32) fail("`include nested too deeply");
		const std::string name = quoted.substr(1, quoted.size() - 2);

		std::vector<fs::path> dirs{from.parent_path()};
		dirs.insert(dirs.end(), includeDirs.begin(), includeDirs.end());
		for (const fs::path &dir : dirs) {
			const fs::path path = dir / name;
			std::ifstream f(path);
			if (!f) continue;
			std::stringstream text;
			text << f.rdbuf();
			return "`file_push \"" + path.string() + "\"\n" +
			       run(text.str(), path, depth + 1) + "\n`file_pop\n";
		}
		fail("include file not found: " + name);
		return "";
	}
};

// ---------------------------------------------------------------- 4. Command line

int main(int argc, char **argv)
{
	try {
		Preprocessor pp;
		std::string file;
		for (int i = 1; i < argc; i++) {
			const std::string a = argv[i];
			if (a.rfind("-D", 0) == 0) {
				const size_t eq = a.find('=');
				const bool has = eq != std::string::npos;
				pp.define(a.substr(2, has ? eq - 2 : std::string::npos), has ? a.substr(eq + 1) : "1");
			} else if (a.rfind("-I", 0) == 0) {
				pp.includeDirs.push_back(a.substr(2));
			} else {
				file = a;
			}
		}
		std::ifstream f(file);
		if (!f) fail("usage: vpp [-DNAME[=value]] [-Idir] file.v");
		std::stringstream text;
		text << f.rdbuf();
		std::cout << pp.run(text.str(), file);
	} catch (const std::exception &e) {
		std::cerr << "error: " << e.what() << "\n";
		return 1;
	}
	return 0;
}