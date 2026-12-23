// CC fork: see CCShaderES.h.
#include "CCShaderES.h"

#include <cctype>
#include <algorithm>
#include <cstdlib>
#include <set>

namespace {

enum class Tk { Space, Ident, Int, Float, Punct, Line };
struct Token {
  Tk type;
  std::string s;
};

std::string StripComments(const std::string& in) {
  std::string out;
  for (size_t i = 0; i < in.size();) {
    if (in.compare(i, 2, "//") == 0) {
      while (i < in.size() && in[i] != '\n') ++i;
    } else if (in.compare(i, 2, "/*") == 0) {
      i += 2;
      while (i < in.size() && in.compare(i, 2, "*/") != 0) {
        if (in[i] == '\n') out += '\n';
        ++i;
      }
      i = std::min(in.size(), i + 2);
      out += ' ';
    } else if (in[i] == '\r') {
      ++i;
    } else {
      out += in[i++];
    }
  }
  return out;
}

bool IsIdent(char c) { return std::isalnum((unsigned char)c) || c == '_'; }

std::vector<Token> Tokenize(const std::string& in, bool bLines) {
  std::vector<Token> t;
  bool bLineStart = true;
  for (size_t i = 0; i < in.size();) {
    const char c = in[i];
    size_t j = i;
    if (std::isspace((unsigned char)c)) {
      if (c == '\n') bLineStart = true;
      t.push_back({Tk::Space, std::string(1, c)});
      ++i;
      continue;
    }
    if (bLines && bLineStart && c == '#') {
      while (j < in.size() && in[j] != '\n') {
        if (in[j] == '\\' && j + 1 < in.size()) ++j;
        ++j;
      }
      t.push_back({Tk::Line, in.substr(i, j - i)});
      i = j;
      continue;
    }
    bLineStart = false;
    if (std::isdigit((unsigned char)c) ||
        (c == '.' && i + 1 < in.size() && std::isdigit((unsigned char)in[i + 1]))) {
      bool bFloat = false;
      if (c == '0' && i + 1 < in.size() && (in[i + 1] == 'x' || in[i + 1] == 'X')) {
        j += 2;
        while (j < in.size() && std::isxdigit((unsigned char)in[j])) ++j;
      } else {
        while (j < in.size()) {
          const char d = in[j];
          if (std::isdigit((unsigned char)d)) {
            ++j;
          } else if (d == '.') {
            bFloat = true;
            ++j;
          } else if (d == 'e' || d == 'E') {
            bFloat = true;
            ++j;
            if (j < in.size() && (in[j] == '+' || in[j] == '-')) ++j;
          } else {
            break;
          }
        }
      }
      std::string s = in.substr(i, j - i);
      if (j < in.size() && (in[j] == 'f' || in[j] == 'F')) {  // 1.0f, not in ES
        if (!bFloat) s += ".0";
        bFloat = true;
        ++j;
      }
      t.push_back({bFloat ? Tk::Float : Tk::Int, s});
      i = j;
      continue;
    }
    if (IsIdent(c)) {
      while (j < in.size() && IsIdent(in[j])) ++j;
      t.push_back({Tk::Ident, in.substr(i, j - i)});
      i = j;
      continue;
    }
    t.push_back({Tk::Punct, std::string(1, c)});
    ++i;
  }
  return t;
}

bool IsIntType(const std::string& s) {
  return s == "int" || s == "ivec2" || s == "ivec3" || s == "ivec4";
}
bool IsFloatType(const std::string& s) {
  return s == "float" || s == "vec2" || s == "vec3" || s == "vec4" ||
         s == "mat2" || s == "mat3" || s == "mat4";
}

size_t Next(const std::vector<Token>& t, size_t i) {
  for (++i; i < t.size() && t[i].type == Tk::Space; ++i) {
  }
  return i;
}
int Prev(const std::vector<Token>& t, size_t i) {
  int p = static_cast<int>(i) - 1;
  while (p >= 0 && t[p].type == Tk::Space) --p;
  return p;
}

bool IsBreak(const Token& k) {
  return k.type == Tk::Line ||
         (k.type == Tk::Punct && (k.s == ";" || k.s == "{" || k.s == "}"));
}

// Marks tokens whose type doesn't affect the expression around them: array
// indices, and the arguments of int(...) or float(...) style constructors.
std::vector<char> Shielded(const std::vector<Token>& t, size_t a, size_t b) {
  std::vector<char> r(b - a, 0);
  std::vector<char> stack;
  int shield = 0;
  for (size_t i = a; i < b; ++i) {
    if (t[i].type == Tk::Punct) {
      const char c = t[i].s[0];
      if (c == '[' || c == '(') {
        bool s = c == '[';
        if (c == '(') {
          const int p = Prev(t, i);
          s = p >= static_cast<int>(a) && t[p].type == Tk::Ident &&
              (IsIntType(t[p].s) || IsFloatType(t[p].s)) &&
              (IsIntType(t[p].s) || t[p].s == "float");
        }
        stack.push_back(s);
        shield += s;
      } else if ((c == ']' || c == ')') && !stack.empty()) {
        shield -= stack.back();
        stack.pop_back();
      }
    }
    r[i - a] = shield > 0;
  }
  return r;
}

}  // namespace

std::string CCConvertShaderToES(
    const std::string& sSource, std::vector<CCUniformDefault>& vDefaults) {
  std::vector<Token> t = Tokenize(StripComments(sSource), true);

  // Uniform initializers: drop them here, the engine sets them after linking.
  for (size_t i = 0; i < t.size(); ++i) {
    if (t[i].type != Tk::Ident || t[i].s != "uniform") continue;
    std::string sType, sName;
    size_t eq = 0, k = i;
    for (k = Next(t, i); k < t.size() && !IsBreak(t[k]); k = Next(t, k)) {
      if (eq == 0 && t[k].type == Tk::Ident) {
        sType = sName;
        sName = t[k].s;
      }
      if (eq == 0 && t[k].s == "=") eq = k;
    }
    if (eq != 0) {
      CCUniformDefault d;
      d.sName = sName;
      d.bInt = IsIntType(sType) || sType == "bool";
      bool bNeg = false;
      for (size_t q = eq; q < k; ++q) {
        if (t[q].type == Tk::Int || t[q].type == Tk::Float) {
          const float f = std::strtof(t[q].s.c_str(), nullptr);
          d.v.push_back(bNeg ? -f : f);
          bNeg = false;
        } else if (t[q].s == "true") {
          d.v.push_back(1);
        } else if (t[q].s == "-") {
          bNeg = true;
        }
        t[q] = {Tk::Space, ""};
      }
      const size_t n = sType.size() == 4 && sType.compare(0, 3, "vec") == 0
                           ? sType[3] - '0'
                           : 1;
      if (d.v.size() == 1 && n > 1) d.v.resize(n, d.v[0]);  // vec3(1.0)
      if (!d.v.empty() && d.v.size() <= 4) vDefaults.push_back(d);
    }
    i = k;
  }

  // Which names are ints, which are floats.
  std::set<std::string> ints, floats, defines;
  for (size_t i = 0; i < t.size(); ++i) {
    if (t[i].type == Tk::Line) {
      std::vector<Token> d = Tokenize(t[i].s, false);
      size_t p = Next(d, 0);
      if (p < d.size() && d[p].s == "define") {
        p = Next(d, p);
        if (p < d.size()) defines.insert(d[p].s);
      } else if (p < d.size() && (d[p].s == "if" || d[p].s == "elif")) {
        for (const Token& x : d)
          if (x.type == Tk::Ident) ints.insert(x.s);  // #if needs integers
      }
      continue;
    }
    if (t[i].type != Tk::Ident) continue;
    const bool bInt = IsIntType(t[i].s);
    if (!bInt && !IsFloatType(t[i].s)) continue;
    size_t k = Next(t, i);
    if (k >= t.size() || t[k].type != Tk::Ident) continue;  // a constructor
    int depth = 0;
    bool bName = true;
    for (; k < t.size() && !IsBreak(t[k]); k = Next(t, k)) {
      if (bName && t[k].type == Tk::Ident) {
        (bInt ? ints : floats).insert(t[k].s);
        bName = false;
      } else if (t[k].s == "(" || t[k].s == "[") {
        ++depth;
      } else if (t[k].s == ")" || t[k].s == "]") {
        if (--depth < 0) break;
      } else if (t[k].s == "," && depth == 0) {
        const size_t n = Next(t, k);
        if (n < t.size() && t[n].type == Tk::Ident &&
            (IsIntType(t[n].s) || IsFloatType(t[n].s) || t[n].s == "in" ||
             t[n].s == "out" || t[n].s == "inout" || t[n].s == "const" ||
             t[n].s == "bool" || t[n].s == "sampler2D"))
          break;  // the next parameter
        bName = true;
      }
    }
  }
  for (const std::string& s : floats) ints.erase(s);

  // A macro used next to ints only (a loop bound) stays an int.
  auto Clauses = [&](auto fn) {
    size_t a = 0;
    for (size_t i = 0; i <= t.size(); ++i) {
      if (i == t.size() || IsBreak(t[i])) {
        if (i > a) fn(a, i);
        a = i + 1;
      }
    }
  };
  // for (int i = 0; i < N; ...): both clauses are ints, even when the same name
  // is a float somewhere else in the shader.
  std::set<size_t> forced;
  for (size_t i = 0; i < t.size(); ++i) {
    if (t[i].type != Tk::Ident || t[i].s != "for") continue;
    const size_t p = Next(t, i), q = p < t.size() ? Next(t, p) : p;
    if (q >= t.size() || !IsIntType(t[q].s)) continue;
    for (size_t k = i, n = 0; k < t.size() && n < 2; ++k) {
      forced.insert(k);
      if (t[k].s == ";") ++n;
    }
  }
  auto IsIntClause = [&](size_t a, size_t b, const std::vector<char>& sh) {
    for (size_t i = a; i < b; ++i)
      if (t[i].type != Tk::Space && forced.count(i)) return true;
    bool bInt = false;
    int depth = 0;
    for (size_t i = a; i < b; ++i) {
      if (t[i].s == "(") ++depth;
      if (t[i].s == ")") --depth;
      if (sh[i - a]) continue;
      if (t[i].type == Tk::Float) return false;
      if (t[i].type != Tk::Ident) continue;
      if (IsFloatType(t[i].s) || floats.count(t[i].s) ||
          t[i].s.compare(0, 3, "gl_") == 0)
        return false;
      if (IsIntType(t[i].s) || ints.count(t[i].s)) bInt = true;
    }
    return bInt;
  };
  for (int pass = 0; pass < 2; ++pass) {
    Clauses([&](size_t a, size_t b) {
      const std::vector<char> sh = Shielded(t, a, b);
      const bool bInt = IsIntClause(a, b, sh);
      for (size_t i = a; i < b; ++i) {
        if (t[i].type == Tk::Ident && defines.count(t[i].s) &&
            (bInt || (sh[i - a] && t[i].s != "float")))
          ints.insert(t[i].s);
      }
    });
  }

  Clauses([&](size_t a, size_t b) {
    const std::vector<char> sh = Shielded(t, a, b);
    if (IsIntClause(a, b, sh)) return;
    for (size_t i = a; i < b; ++i) {
      if (sh[i - a]) continue;
      if (t[i].type == Tk::Int && t[i].s.find('x') == std::string::npos) {
        t[i] = {Tk::Float, t[i].s + ".0"};
      } else if (t[i].type == Tk::Ident && ints.count(t[i].s)) {
        const size_t n = Next(t, i);
        const int p = Prev(t, i);
        const std::string sN = n < b ? t[n].s : "", sN2 = n + 1 < b ? t[n + 1].s : "";
        const std::string sP = p >= static_cast<int>(a) ? t[p].s : "";
        const bool bWritten =
            (sN == "=" && sN2 != "=") || (sN == "+" && (sN2 == "+" || sN2 == "=")) ||
            (sN == "-" && (sN2 == "-" || sN2 == "=")) || IsIntType(sP) || sP == "." ||
            sN == "(" || sN == "[" || sN == ".";
        if (!bWritten) t[i].s = "float(" + t[i].s + ")";
      }
    }
  });

  std::string out;
  for (Token& k : t) {
    if (k.type == Tk::Line) {
      std::vector<Token> d = Tokenize(k.s, false);
      size_t p = Next(d, 0);
      if (p < d.size() && d[p].s == "define") {
        p = Next(d, p);
        const bool bKeep = p < d.size() && ints.count(d[p].s) != 0;
        int idx = 0;
        k.s.clear();
        for (size_t q = 0; q < d.size(); ++q) {
          if (d[q].s == "[") ++idx;
          if (d[q].s == "]") --idx;
          if (q > p && !bKeep && idx == 0 && d[q].type == Tk::Int) d[q].s += ".0";
          k.s += d[q].s;
        }
      }
    }
    out += k.s;
  }
  return out;
}
