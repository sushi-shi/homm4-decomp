"""Every definition that differs from one of ours by a single change, for `homm4 sema forms --climb`.

    if (a && b)             -->   if (a)              bool value = a;       if (b && a)      ...
        x = f(y);                     if (b)
                                          x = f(y);

A rule is a generator: it gives the name of a change and the new text. It reads the text by lines and words, so some of what it gives does not
compile; the search leaves that out. A rule changes how something is written, not what it does, but for the assertions and the tests of a pointer
that a release cannot show. A name `value_` stands where a form needs a name that we do not know.
"""
from __future__ import annotations

import re
from collections import Counter, defaultdict
from collections.abc import Callable, Iterator
from dataclasses import dataclass, field
from functools import cache, cached_property
from typing import NamedTuple

from homm4.core.project import ROOT

Change = tuple[str, str | None]
KEYWORDS = frozenset("if for while switch return sizeof assert do else new delete static_cast const_cast reinterpret_cast dynamic_cast VA DATA_AT "
                     "operator int bool float double unsigned char".split())
TURNED = {"<": ">", ">": "<", "<=": ">=", ">=": "<="}
NEGATED = {"==": "!=", "!=": "==", "<": ">=", ">=": "<", ">": "<=", "<=": ">"}
OPERAND = r"(?:[\w.\->:]|\([^()]*\)|\[[^\[\]]*\])+"
LEAVES = re.compile(r"(return\b[^;]*|continue|break);$")
NUMBERS = ("int", "bool", "float", "double", "unsigned int")
#: So many assertions of one kind are tried.
ASSERTIONS = 90


def indent(line: str) -> str:
    return line[:len(line) - len(line.lstrip("\t"))]


def shifted(lines: list[str], by: int) -> list[str]:
    return [line if not line.strip() else "\t" * by + line if by > 0 else line[-by:] for line in lines]


def close(text: str, at: int) -> int:
    """The place of the parenthesis that closes the one at `at`, or -1."""
    depth = 0
    for place in range(at, len(text)):
        depth += (text[place] == "(") - (text[place] == ")")
        if not depth:
            return place
    return -1


def expression_start(text: str, at: int) -> int:
    """Where the expression begins whose last name starts at `at`: `a.b()->` in front of `c(`."""
    while match := re.search(r"(->|\.|::)$", text[:at]):
        at = match.start()
        while at and text[at - 1] in ")]":
            closing, depth = text[at - 1], 0
            opening = "(" if closing == ")" else "["
            for place in range(at - 1, -1, -1):
                depth += (text[place] == closing) - (text[place] == opening)
                if not depth:
                    at = place
                    break
            else:
                return at
        if word := re.search(r"\w+$", text[:at]):
            at = word.start()
        elif not re.search(r"(->|\.|::)$", text[:at]):
            return at
    return at


def negated(condition: str) -> str:
    depth, condition = 0, condition.strip()
    for place, letter in enumerate(condition):
        depth += (letter in "([") - (letter in ")]")
        if not depth and condition[place:place + 4] in (" && ", " || "):
            return f"!({condition})"
    match = re.match(r"(.*?) (==|!=|<=|>=|<|>) (.*)$", condition, re.S)
    if match and match[1].count("(") == match[1].count(")"):
        return f"{match[1]} {NEGATED[match[2]]} {match[3]}"
    if condition.startswith("!"):
        return condition[2:-1] if condition.startswith("!(") and condition.endswith(")") else condition[1:]
    return f"!{condition}" if re.match(r"[\w.\->:]+(\(.*\))?$", condition, re.S) else f"!({condition})"


@dataclass(frozen=True, slots=True)
class Local:
    first: int
    end: int
    type: str
    value: str | None       # what it is set to where it is declared

    @property
    def bare(self) -> str:
        return self.type.replace("const ", "").replace(" const", "")


@dataclass(frozen=True)
class Text:
    """A definition by its lines. A statement is a pair of lines, the second one behind it; the head of a block is one, too."""
    text: str
    lines: list[str] = field(init=False)
    top: int = field(init=False)        # the first line of the body

    def __post_init__(self) -> None:
        object.__setattr__(self, "lines", self.text.splitlines(keepends=True))
        object.__setattr__(self, "top", next((number for number, line in enumerate(self.lines) if line.rstrip() == "{"), len(self.lines)) + 1)

    @cached_property
    def statements(self) -> list[tuple[int, int]]:
        found, at, last = [], self.top, len(self.lines) - 1
        while at < last:
            line = self.lines[at].strip()
            if not line or line.startswith(("//", "#", "{", "}", "case ", "default:")) or line == "else":
                at += 1
                continue
            end, depth = at + 1, self.lines[at].count("(") - self.lines[at].count(")")
            while end < last and (depth > 0 or self.lines[end].strip().startswith(("&&", "||", "?", ": ", "+ ", "- ", "* "))
                                  or not re.search(r"[;){}]\s*(//.*)?$", self.lines[end - 1].rstrip())):
                depth += self.lines[end].count("(") - self.lines[end].count(")")
                end += 1
            found.append((at, end))
            at = end
        return found

    @cached_property
    def locals(self) -> dict[str, Local]:
        found = {}
        for first, end in self.statements:
            match = re.match(r"\t+((?:const |unsigned |struct |std::)*[\w:]+(?:<.*>)?(?: const)?(?: ?[*&])*)\s+(\w+)(\s*=\s*(.*))?;\s*(?://.*)?$",
                             self.part(first, end).rstrip("\n"), re.S)
            if match and match[1] not in ("return", "delete", "goto", "else", "throw", "new"):
                found[match[2]] = Local(first, end, match[1], match[4])
        return found

    def part(self, first: int, end: int | None = None) -> str:
        return "".join(self.lines[first:end])

    def put(self, first: int, end: int, *new: str) -> str:
        return "".join([*self.lines[:first], *new, *self.lines[end:]])

    def hangs(self, first: int) -> bool:
        """Whether the statement is the only one of an `if` or a loop, without braces."""
        front = next((line for line in reversed(self.lines[:first]) if line.strip() and not line.strip().startswith("//")), "")
        return len(indent(front)) < len(indent(self.lines[first])) and front.strip() != "{" and not re.match(r"\s*(case\b.*|default):", front)

    def declared_before(self, first: int, end: int, new: str, *declarations: str) -> str | None:
        """The statement as `new`, with declarations in front of it; a statement that hangs on an `if` gets braces."""
        into = indent(self.lines[first])
        own = [f"{into}{declaration}\n" for declaration in declarations]
        if self.hangs(first):
            if re.match(r"\s*(if|for|while|do|switch)\b", self.lines[first]):
                return None
            return self.put(first, end, f"{into[:-1]}{{\n", *own, "\n", new, f"{into[:-1]}}}\n")
        if re.match(r"\s*else if", self.lines[first]):
            return None
        front = self.lines[first - 1]
        gap = [] if front.strip() in ("", "{") or re.match(r"\s*[\w:<>*& ]+ \w+( = .*)?;\s*$", front) else ["\n"]
        return self.put(first, end, *gap, *own, "\n", new)

    def at_top(self, declaration: str, first: int, end: int, new: str) -> str:
        """A declaration at the top of the function, and the statement as `new`."""
        gap = "" if re.match(r"\t[\w:<>*& ]+ \w+( = .*)?;", self.lines[self.top]) else "\n"
        return "".join([*self.lines[:self.top], f"\t{declaration}\n", gap, *self.lines[self.top:first], new, *self.lines[end:]])

    def ahead(self, at: int) -> int:
        """The next line with code."""
        while at < len(self.lines) and (not self.lines[at].strip() or self.lines[at].strip().startswith("//")):
            at += 1
        return at

    def starts(self, at: int, word: str) -> bool:
        return at < len(self.lines) and self.lines[at].strip().startswith(word)

    def end(self, first: int) -> int:
        """The line behind the statement or the block at `first`; the `else` of an `if` is not followed."""
        depth = len(indent(self.lines[first]))
        if self.lines[first].strip() == "{":
            return next((at for at in range(first + 1, len(self.lines))
                         if self.starts(at, "}") and len(indent(self.lines[at])) == depth), len(self.lines) - 1) + 1
        for at in range(first, len(self.lines)):
            if re.search(r"[;}]\s*(//.*)?$", self.lines[at].rstrip()) and (
                    at + 1 == len(self.lines) or not self.lines[at + 1].strip() or len(indent(self.lines[at + 1])) <= depth):
                return at + 1
        return len(self.lines)

    def body(self, first: int, end: int) -> list[str]:
        return self.lines[first + 1:end - 1] if self.lines[first].strip() == "{" else self.lines[first:end]

    def block_end(self, at: int, depth: int) -> int:
        """The line that closes the block with `depth` tabs in which `at` stands."""
        while at < len(self.lines) and not (self.starts(at, "}") and len(indent(self.lines[at])) == depth):
            at += 1
        return at

    def way_out(self, at: int) -> str | None:
        """What the code does from line `at` on, if it does nothing but leave: `return x;`, `continue;`."""
        while (at := self.ahead(at)) < len(self.lines):
            line = self.lines[at].strip()
            if LEAVES.match(line):
                return line
            if not line.startswith("}"):
                return None
            depth = len(indent(self.lines[at]))
            if not depth:
                return "return;"
            opening = next((above for above in range(at - 1, -1, -1) if self.lines[above].strip() == "{" and len(indent(self.lines[above])) == depth), 0)
            above = next((line for line in reversed(self.lines[:opening]) if len(indent(line)) == depth and line.strip()), "")
            if re.match(r"\s*(for|while)\b", above):
                return "continue;"
            if re.match(r"\s*(switch|do)\b", above):
                return None
            at += 1
            while self.starts(self.ahead(at), "else"):
                at = self.end(self.ahead(at) + 1)
        return None


# What the headers say of a name.

@cache
def sources() -> list[str]:
    paths = [*(ROOT / "include").rglob("*.h"), *(ROOT / "src/game").glob("*.cpp")]
    return [re.sub(r"//[^\n]*", "", path.read_text("latin-1")) for path in paths]


@cache
def results() -> dict[str, list[str]]:
    """Function -> what functions of this name return, the most frequent first."""
    found: dict[str, Counter[str]] = defaultdict(Counter)
    for text in sources():
        for match in re.finditer(r"(?m)^\s*(?:virtual\s+|static\s+|inline\s+)*((?:unsigned\s+)?[\w:]+(?:<[\w:*, <>]*>)?(?:\s+const)?\s*[&*]*)"
                                 r"\s+(?:\w+::)*(\w+)\(", text):
            kind = " ".join(match[1].split())
            if kind not in ("return", "else", "new", "delete", "void", "goto", "case", "throw", "class", "struct", "typedef"):
                found[match[2]][kind] += 1
    return {name: [kind for kind, _ in kinds.most_common(2)] for name, kinds in found.items()}


@cache
def getters() -> tuple[dict[str, set[str]], dict[str, set[str]]]:
    """What an inline function without arguments returns -> its names; a member -> the functions that set it."""
    get, put = defaultdict(set), defaultdict(set)
    for text in sources():
        for match in re.finditer(r"\b(\w+)\(\)\s*(?:const)?\s*\{\s*return ([^;{}]+);\s*\}", text):
            what = " ".join(match[2].split())
            if len(what) < 90 and re.search(r"\bm_\w+", what):
                get[what].add(match[1])
        for match in re.finditer(r"\bvoid\s+(\w+)\([^(),]*?(\w+)\)\s*\{\s*(m_\w+) = (\w+);\s*\}", text):
            if match[2] == match[4]:
                put[match[3]].add(match[1])
    return get, put


@cache
def questions(class_: str) -> list[str]:
    """The functions of a class and of its bases that answer with a `bool` and have no arguments."""
    for text in sources():
        if match := re.search(rf"(?m)^(\s*)(?:class|struct) {class_}\b([^;{{]*)\{{(?s:(.*?))^\1\}}", text):
            own = re.findall(r"\bbool\s+(\w+)\(\)\s*const", match[3])
            return [*own, *(name for base in re.findall(r"\bt_\w+", match[2]) if base != class_ for name in questions(base) if name not in own)][:25]
    return []


# The rules.

def names_for_parts(own: Text) -> Iterator[Change]:
    """A call, a sum or a comparison inside of a statement gets a name in front of it."""
    for first, end in own.statements:
        text = own.part(first, end)
        parts = set()
        for match in re.finditer(r"\b(\w+)\(", text):
            last = close(text, match.end() - 1)
            if match[1] not in KEYWORDS and match.start() and last >= 0:
                parts |= {(expression_start(text, match.start()), last + 1, kind.replace(" &", "&")) for kind in results().get(match[1], ["int"])}
        for match in re.finditer(r"(?<![\w.>])[\w.\->]+(?:\([^()]*\))?(?: [-+*/] [\w.\->]+(?:\([^()]*\))?)+", text):
            parts |= {(*match.span(), "int"), (*match.span(), "float")}
        for match in re.finditer(r"(?:(?<=[&|] )|(?<=\())[^()&|]+(?:\([^()]*\)[^()&|]*)*(?:==|!=|<=|>=|<|>)[^()&|]+(?:\([^()]*\))?(?= [&|]|\))", text):
            parts.add((*match.span(), "bool"))
        for match in re.finditer(r"(?<![\w.>\]&])\*?\w+(?:(?:->|\.)\w+(?!\w*\()|\[[^\[\]]*\])+(?![\w(]|->|\.|\[)", text):
            if not re.match(rf"\s*{re.escape(match[0])} [-+*/|&]?= ", text) and not re.fullmatch(r"[\d.f]+", match[0]):
                parts |= {(*match.span(), "int"), (*match.span(), "bool"), (*match.span(), "unsigned char")}
        for start, last, kind in sorted(parts):
            part = text[start:last]
            if "\n" in part or part == text.strip().rstrip(";") or re.match(rf"\s*[\w:<>*& ]+\s+\w+ = {re.escape(part)};$", text):
                continue
            # What a loop asks again cannot stand in front of it; the start of its variable can.
            if re.match(r"\s*(while|for)\b", text) and not (text.lstrip().startswith("for") and re.search(r"[<>=] $", text[:start])):
                continue
            yield f"{kind} for {part[:50]}", own.declared_before(first, end, f"{text[:start]}value_{text[last:]}", f"{kind} value_ = {part};")


def spelling(own: Text) -> Iterator[Change]:
    """`i++` and `++i`, the sides of a comparison or a sum, `x += y`, the size of a container, two kinds of iterators."""
    for first, end in own.statements:
        text = own.part(first, end)

        def with_(match: re.Match[str], new: str) -> str:
            return own.put(first, end, text[:match.start()] + new + text[match.end():])

        for match in re.finditer(r"(\+\+|--)([\w.\->]+)", text):
            yield f"{match[2]}{match[1]}", with_(match, match[2] + match[1])
        for match in re.finditer(r"([\w.\->]*\w)(\+\+|--)", text):
            yield f"{match[2]}{match[1]}", with_(match, match[2] + match[1])
        for match in re.finditer(rf"(?:(?<=[&|] )|(?<=\()|(?<== ))({OPERAND}) (==|!=|<=|>=|<|>|\+|\*) ({OPERAND})", text):
            yield f"sides turned: {match[0][:40]}", with_(match, f"{match[3]} {TURNED.get(match[2], match[2])} {match[1]}")
        for match in re.finditer(rf"({OPERAND})\.size\(\) (==|!=|>) 0", text):
            yield f"empty() for {match[0][:40]}", with_(match, f"{'' if match[2] == '==' else '!'}{match[1]}.empty()")
        if match := re.match(r"(\s*)([\w.\->\[\]]+) ([-+*/])= (.*);$", text.rstrip()):
            other = match[4] if " " not in match[4] else f"({match[4]})"
            yield f"long: {text.strip()[:40]}", own.put(first, end, f"{match[1]}{match[2]} = {match[2]} {match[3]} {other};\n")
        if match := re.match(r"(\s*)([\w.\->\[\]]+) = \2 ([-+*/]) (.*);$", text.rstrip()):
            yield f"short: {text.strip()[:40]}", own.put(first, end, f"{match[1]}{match[2]} {match[3]}= {match[4]};\n")
        if re.search(r"::iterator\b", text):
            yield "const_iterator", own.put(first, end, re.sub(r"::iterator\b", "::const_iterator", text))
        if "::const_iterator" in text:
            yield "iterator", own.put(first, end, text.replace("::const_iterator", "::iterator"))


def conditions(own: Text) -> Iterator[Change]:
    """`return a == b;` with an `if`, `if (a && b)` as two, `== true`, `? :` and `if` with `else`."""
    for first, end in own.statements:
        text = own.part(first, end).rstrip()
        into = indent(text)
        if match := re.match(r"\t+return ([^;]*(?:==|!=|<|>|&&|\|\||!)[^;]*);$", text, re.S):
            head = f"{into}if ({match[1]})\n{into}\treturn true;\n"
            yield "if, return true", own.put(first, end, f"{head}{into}return false;\n")
            yield "if, return true, else", own.put(first, end, f"{head}{into}else\n{into}\treturn false;\n")
            yield "return ? true : false", own.put(first, end, f"{into}return ({match[1]}) ? true : false;\n")
            yield "bool for the result", own.put(first, end, f"{into}bool value_ = {match[1]};\n\n{into}return value_;\n")
        if (match := re.match(r"\t+return (.*) \? (.*) : (.*);$", text, re.S)) and match[1].count("(") == match[1].count(")"):
            head = f"{into}if ({match[1]})\n{into}\treturn {match[2]};\n"
            yield "two returns", own.put(first, end, f"{head}{into}return {match[3]};\n")
            yield "two returns, else", own.put(first, end, f"{head}{into}else\n{into}\treturn {match[3]};\n")
        if (match := re.match(r"\t+((?:[\w:*& ]+ )?)([\w.\->\[\]]+) = (.*) \? (.*) : (.*);$", text)) and "(" not in match[1]:
            condition = match[3][1:-1] if match[3].startswith("(") and close(match[3], 0) == len(match[3]) - 1 else match[3]
            yield "if for ? :", own.put(first, end, f"{into}{match[1]}{match[2]};\n\n" if match[1] else "", f"{into}if ({condition})\n",
                                        f"{into}\t{match[2]} = {match[4]};\n{into}else\n{into}\t{match[2]} = {match[5]};\n")
        if not (match := re.match(r"\t+if \((.*)\)$", text, re.S)) or end >= len(own.lines) - 1:
            continue
        condition, depth, behind = match[1], 0, own.end(end)
        follows_else = own.starts(own.ahead(behind), "else")
        for place, letter in enumerate(condition):
            depth += (letter in "([") - (letter in ")]")
            left, joint, right = condition[:place], condition[place:place + 4], condition[place + 4:]
            if not depth and joint == " && " and " || " not in condition and not follows_else:
                yield f"two ifs, {left[:20]}", own.put(first, behind, f"{into}if ({left})\n{into}{{\n{into}\tif ({right})\n",
                                                       *shifted(own.lines[end:behind], 1), f"{into}}}\n")
            if not depth and joint == " || " and " && " not in condition and own.lines[end].strip() != "{" and not follows_else:
                yield f"two ifs, {left[:20]}", own.put(first, behind, f"{into}if ({left})\n", *own.lines[end:behind], f"{into}if ({right})\n",
                                                       *own.lines[end:behind])
        if not re.search(r"&&|\|\||==|!=|<|>", condition):
            turned = condition.startswith("!")
            for other in (" == false", " != true", " == 0") if turned else (" == true", " != false", " != 0"):
                yield f"{condition[:30]}{other}", own.put(first, end, f"{into}if ({condition[turned:]}{other})\n")
        if end + 2 < len(own.lines) and own.lines[end + 1].strip() == "else":
            one, two = (re.match(r"\s*([\w.\->\[\]]+) = (.*);$", own.lines[at].rstrip()) for at in (end, end + 2))
            if one and two and one[1] == two[1]:
                yield f"? : for {one[1]}", own.put(first, end + 3, f"{into}{one[1]} = {condition} ? {one[2]} : {two[2]};\n")


def ways_out(own: Text) -> Iterator[Change]:
    """An early `return` or `continue` for a block, a block for an early one, `else` behind it, `if` and `else` turned."""
    for first, end in own.statements:
        match = re.match(r"\t+(else )?if \((.*)\)$", own.part(first, end).rstrip(), re.S)
        if not match or end >= len(own.lines):
            continue
        into, depth = indent(own.lines[first]), len(indent(own.lines[first]))
        behind = own.end(end)
        body = own.body(end, behind)
        only = [line.strip() for line in body if line.strip()]
        leaves = bool(only and LEAVES.match(only[-1]))
        next_ = own.ahead(behind)
        head = f"{into}if ({negated(match[2])})\n"
        if own.starts(next_, "else if") and leaves:
            yield "if for else if", own.put(next_, next_ + 1, own.lines[next_].replace("else if", "if", 1))
        elif own.starts(next_, "else") and len(indent(own.lines[next_])) == depth:
            last = own.end(next_ + 1)
            yield "if and else turned", own.put(first, last, f"{into}{match[1] or ''}if ({negated(match[2])})\n", *own.lines[next_ + 1:last],
                                                f"{into}else\n", *own.lines[end:behind])
            if leaves and not match[1]:
                yield "no else behind the way out", own.put(behind, last, "\n", *shifted(own.body(next_ + 1, last), -1))
        if match[1] or own.starts(next_, "else"):
            continue
        out = own.way_out(behind)
        if out and not (len(only) == 1 and leaves):
            yield f"{out} first", own.put(first, behind, f"{head}{into}\t{out}\n\n", *shifted(body, -1))
        if not leaves:
            continue
        last = own.block_end(next_, depth - 1)
        rest = own.lines[next_:last]
        if not rest or re.search(r"(?m)^\s*(case\b|default:)", "".join(rest)):
            continue
        yield "else behind the way out", own.put(behind, last, f"{into}else\n{into}{{\n", *shifted(rest, 1), f"{into}}}\n")
        if own.starts(next_, "if (") and len(indent(own.lines[next_])) == depth:
            yield "else if behind the way out", own.put(next_, next_ + 1, f"{into}else {own.lines[next_].lstrip()}")
        if len(only) == 1:
            block = [head, f"{into}{{\n", *shifted(rest, 1), f"{into}}}\n"]
            if rest[-1].strip() == only[0]:
                yield f"a block, one {only[0]}", own.put(first, last, head, f"{into}{{\n", *shifted(rest[:-1], 1), f"{into}}}\n{into}{only[0]}\n")
            elif only[0] == "continue;" or own.way_out(last) == only[0]:
                yield f"a block for {only[0]}", own.put(first, last, *block)
            if only[0].startswith("return"):
                yield f"a block, {only[0]} behind it", own.put(first, last, *block, f"{into}{only[0]}\n")


def loops(own: Text) -> Iterator[Change]:
    """`for`, `while` and `do` for each other, an endless loop, and where the variable stands."""
    for first, end in own.statements:
        text = own.part(first, end).rstrip()
        into = indent(text)
        if match := re.match(r"\t+for \((int|unsigned int|unsigned|[\w:<>]+) (\w+) = ([^;]*);(.*)$", text, re.S):
            head = f"{into}for ({match[2]} = {match[3]};{match[4]}\n"
            yield f"{match[2]} in front of for", own.declared_before(first, end, head, f"{match[1]} {match[2]};")
            yield f"{match[2]} at the top", own.at_top(f"{match[1]} {match[2]};", first, end, head)
        if (match := re.match(r"\t+for \((\w+) = ([^;]*);(.*)$", text, re.S)) and not own.hangs(first):
            yield f"{match[1]} set in front of for", own.put(first, end, f"{into}{match[1]} = {match[2]};\n{into}for (;{match[3]}\n")
            yield f"{match[1]} set twice", own.put(first, first, f"{into}{match[1]} = {match[2]};\n")
        if end >= len(own.lines) or not (match := re.match(r"\t+(?:while \((.*)\)|for \(([^;]*); ([^;]+); ([^;]*)\))$", text, re.S)):
            continue
        behind = own.end(end)
        body = own.body(end, behind)
        goes_on = any("continue" in line for line in body)
        if match[1] is None:
            start, step = f"{into}{match[2]};\n" if match[2] else "", f"{into}\t{match[4]};\n" if match[4] else ""
            if not goes_on:
                yield "while for for", own.put(first, behind, start, f"{into}while ({match[3]})\n{into}{{\n", *body, step, f"{into}}}\n")
                yield "do for for", own.put(first, behind, start, f"{into}do\n{into}{{\n", *body, step, f"{into}}} while ({match[3]});\n")
        elif count := re.match(r"(\w+)--$", match[1]):
            yield "for, downwards", own.put(first, end, f"{into}for (; {count[1]}; {count[1]}--)\n")
            yield "while > 0", own.put(first, behind, f"{into}while ({count[1]} > 0)\n{into}{{\n", *body, f"{into}\t{count[1]}--;\n{into}}}\n")
        else:
            yield "an endless loop", own.put(first, behind, f"{into}while (true)\n{into}{{\n{into}\tif ({negated(match[1])})\n{into}\t\tbreak;\n\n",
                                             *body, f"{into}}}\n")
            step = next((line for line in reversed(body) if line.strip()), "")
            if re.match(r"\t+(\w+\+\+|\w+--|\+\+\w+|--\w+|\w+ [-+]= \w+);$", step.rstrip()) and not goes_on:
                yield "for for while", own.put(first, behind, f"{into}for (; {match[1]}; {step.strip()[:-1]})\n{into}{{\n",
                                               *body[:len(body) - 1 - body[::-1].index(step)], f"{into}}}\n")


def locals_(own: Text) -> Iterator[Change]:
    """A local without a name, at another place, with another type, declared and set apart."""
    for name, local in own.locals.items():
        rest, into = own.part(local.end), indent(own.lines[local.first])
        if local.value is None:
            at = next((at for at in range(local.end, len(own.lines)) if re.match(rf"\s*{name} = .*;$", own.lines[at].rstrip())), None)
            if at is not None and not re.search(rf"\b{name}\b", own.part(local.end, at)):
                yield f"{name} declared where it is set", "".join([*own.lines[:local.first], *own.lines[local.end:at], indent(own.lines[at]),
                                                                   f"{local.type} {own.lines[at].strip()}\n", *own.lines[at + 1:]])
            if local.type in NUMBERS or "*" in local.type:
                yield f"{name} = 0", own.put(local.first, local.end, f"{into}{local.type} {name} = 0;\n")
            continue
        simple = re.fullmatch(r"[\w.\->:()\[\]]+", local.value) or (
            re.match(r"[\w:.\->]+\(.*\)$", local.value) and close(local.value, local.value.index("(")) == len(local.value) - 1)
        value = local.value if simple else f"({local.value})"
        uses = list(re.finditer(rf"\b{name}\b", rest))
        front = own.lines[:local.first]
        if 1 <= len(uses) <= 6:
            without = "".join([*front, re.sub(rf"\b{name}\b", lambda _: value, rest)])
            yield f"{name} without a name", without.replace("{\n\n", "{\n")
        if 2 <= len(uses) <= 6 and "&" not in local.type:
            for number, use in enumerate(uses, 1):
                yield f"{name} written out, use {number}", "".join([*own.lines[:local.end], rest[:use.start()], value, rest[use.end():]])
        assignment = f"{into}{name} = {local.value};\n"
        if "&" not in local.type:
            yield f"{name} declared, then set", own.put(local.first, local.end, f"{into}{local.bare} {name};\n\n", assignment)
            yield f"{name} at the top", own.at_top(f"{local.bare} {name};", local.first, local.end, assignment)
            if local.bare in NUMBERS or "*" in local.bare:
                yield f"{name} = 0 at the top", own.at_top(f"{local.bare} {name} = 0;", local.first, local.end, assignment)
            if re.fullmatch(r"[\w:]*t_\w+|std::string", local.bare):
                yield f"{name} as a reference", own.put(local.first, local.end, f"{into}{local.bare} const& {name} = {local.value};\n")
        elif "*" not in local.type:
            pointed = re.sub(rf"\b{name}\b(?!->)", f"*{name}", re.sub(rf"\b{name}\.", f"{name}->", rest))
            yield f"{name} as a pointer", "".join([*front, f"{into}{local.type.replace('&', '*')} {name} = &{local.value};\n", pointed])
            yield f"{name} as a copy", own.put(local.first, local.end, f"{into}{local.bare.replace('&', '').strip()} {name} = {local.value};\n")


def constants(own: Text) -> Iterator[Change]:
    """A number with a name, in front of its use or as a constant of the function, whose 7 bytes no release shows."""
    body = re.sub(r'//.*|"[^"]*"', "", own.part(own.top))
    for number, uses in Counter(re.findall(r"(?<![\w.])(-?k_\w+|\d+(?:\.\d+f?)?)(?![\w.(])", body)).items():
        kind, word = "float" if "." in number else "int", rf"(?<![\w.]){re.escape(number)}(?![\w.(])"
        for first, end in own.statements:
            text = own.part(first, end)
            if re.search(word, text) and not re.match(r"\s*[\w:<>*& ]+\s+\w+ = -?\w+;$", text):
                yield f"{number} with a name", own.declared_before(first, end, re.sub(word, "value_", text), f"{kind} value_ = {number};")
                if uses > 1:
                    yield f"{number} with a name, from here", own.declared_before(first, len(own.lines), re.sub(word, "value_", own.part(first)),
                                                                                  f"{kind} value_ = {number};")
        if number not in ("0", "1") and not number.startswith(("k_", "-k")):
            yield f"{number} as a constant", "".join([*own.lines[:own.top], f"\t{kind} const k_value_ = {number};\n\n",
                                                      re.sub(word, "k_value_", own.part(own.top))])


def members(own: Text) -> Iterator[Change]:
    """The function of a class that gives or sets a member, for the member."""
    get, put = getters()
    for match in re.finditer(r"((?:\b[\w.()\[\]>-]*?(?:->|\.))?)\b(m_\w+)\b(?!\()", own.text):
        for name in sorted(get.get(match[2], ())):
            yield f"{name}() for {match[0]}", own.text[:match.start()] + f"{match[1]}{name}()" + own.text[match.end():]
    for match in re.finditer(r"(?m)^(\t+)((?:[\w.()\[\]>-]*?(?:->|\.))?)(m_\w+) = ([^;]*);$", own.text):
        for name in sorted(put.get(match[3], ())):
            yield f"{name}({match[4][:20]})", own.text[:match.start()] + f"{match[1]}{match[2]}{name}({match[4]});" + own.text[match.end():]
    for what, names in get.items():
        words = re.split(r"(?<![\w.>])(m_\w+)", what)
        if len(words) < 3 or words == ["", words[1], ""] or not all(word in own.text for word in words[1::2]):
            continue
        pattern = "".join(re.escape(word).replace(r"\ ", r"\s+") if number % 2 == 0 else
                          (r"(?P<object>(?:[\w.()\[\]>-]*?(?:->|\.))?)" if number == 1 else "(?P=object)") + re.escape(word)
                          for number, word in enumerate(words))
        for match in re.finditer(rf"(?<![\w.>]){pattern}(?![\w(])", own.text):
            for name in sorted(names):
                yield f"{name}() for {what[:40]}", own.text[:match.start()] + f"{match['object']}{name}()" + own.text[match.end():]


def unread(own: Text) -> Iterator[Change]:
    """What a release cannot show: one more test of a pointer, and a local that nothing uses."""
    pointers = re.findall(r"\*\s*(\w+)(?=[,)])", own.part(0, own.top))
    for first, end in own.statements:
        pointers += [name for name, local in own.locals.items() if local.end == first and "*" in local.type]
        if match := re.match(r"(\t+)((?:else )?if|while) \((.*)\)$", own.part(first, end).rstrip(), re.S):
            condition = f"({match[3]})" if " || " in match[3] else match[3]
            for name in pointers:
                if not re.search(rf"\b{name} != 0|!{name}\b", condition):
                    yield f"&& {name} != 0", own.put(first, end, f"{match[1]}{match[2]} ({condition} && {name} != 0)\n")
                    yield f"{name} != 0 &&", own.put(first, end, f"{match[1]}{match[2]} ({name} != 0 && {condition})\n")
    for declaration in ("int value_;", "std::list<int>::iterator value_;"):
        yield f"{declaration} that nothing reads", own.at_top(declaration, own.top, own.top, "")
    for first, _ in own.statements:
        if not own.hangs(first) and not re.match(r"\s*else", own.lines[first]):
            yield "int value_ = 0; that nothing reads", own.put(first, first, f"{indent(own.lines[first])}int value_ = 0;\n")


def moves(own: Text) -> Iterator[Change]:
    """A statement over one to three of its neighbours."""
    blocks: dict[int, list[tuple[int, int]]] = defaultdict(list)
    for first, end in own.statements:
        depth = len(indent(own.lines[first]))
        for deeper in [each for each in blocks if each > depth]:
            del blocks[deeper]
        if own.hangs(first) or not own.part(first, end).rstrip().endswith(";") or re.search(r"\b(return|break|continue|goto|else)\b", own.part(first, end)):
            blocks[depth] = []
            continue
        if blocks[depth] and any(line.strip() for line in own.lines[blocks[depth][-1][1]:first]):
            blocks[depth] = []
        text = own.part(first, end)
        declared = [name for name, local in own.locals.items() if local.first == first]
        for before in range(len(blocks[depth]) - 1, max(-1, len(blocks[depth]) - 4), -1):
            over_first, over_end = blocks[depth][before]
            over = own.part(over_first, over_end)
            names = [*declared, *(name for name, local in own.locals.items() if local.first == over_first)]
            if any(re.search(rf"\b{name}\b", text) and re.search(rf"\b{name}\b", over) for name in names):
                break
            yield f"[{text.strip()[:40]}] in front of [{over.strip()[:40]}]", "".join(
                [*own.lines[:over_first], text, *own.lines[over_first:first], *own.lines[end:]])
            if before == len(blocks[depth]) - 1:
                continue
            next_first = blocks[depth][before + 1][0]
            yield f"[{over.strip()[:40]}] behind [{text.strip()[:40]}]", "".join(
                [*own.lines[:over_first], *own.lines[next_first:end], over, *own.lines[end:]])
        blocks[depth].append((first, end))


def assertions(own: Text) -> Iterator[Change]:
    """An assertion about a pointer, a number or an index, in front of each statement behind its declaration."""
    head = own.part(0, own.top)
    known = [(name, 0, "*") for name in re.findall(r"\*\s*(\w+)(?=[,)])", head)] + [(name, 0, "int") for name in re.findall(r"\bint (\w+)(?=[,)])", head)]
    for name, local in own.locals.items():
        if "*" in local.type or "ptr<" in local.type or local.bare in ("int", "unsigned int"):
            known.append((name, local.end, "int" if local.bare.endswith("int") else "*"))
    places = [first for first, _ in own.statements if not own.hangs(first) and not re.match(r"\s*else", own.lines[first])]

    def at(place: int, what: str) -> Change:
        return f"assert({what})", own.put(place, place, f"{indent(own.lines[place])}assert({what});\n")

    count = 0
    for name, declared, kind in known:
        behind = [place for place in places if place >= declared and re.search(rf"\b{name}\b", own.part(place))]
        class_ = re.search(rf"\b(t_\w+)(?: const)?\s*\*\s*{name}\b", own.text)
        if kind == "int":
            yield from (at(place, f"{name} {test}") for place in behind[:3] for test in (">= 0", "> 0", "!= 0"))
            continue
        for place in behind[:max(0, ASSERTIONS - count)]:
            count += 1
            yield at(place, f"{name} != 0")
        yield from (at(place, f"{name}->{question}()") for question in (questions(class_[1]) if class_ else ()) for place in behind[:4])
    for match in re.finditer(r"(\b[\w.()>-]+)\[(\w+)\]", own.text):
        line = own.text[:match.start()].count("\n")
        yield from (at(first, f"{match[2]} < {match[1]}.size()") for first, end in own.statements if first <= line < end and first in places)


RULES: tuple[Callable[[Text], Iterator[Change]], ...] = (names_for_parts, spelling, conditions, ways_out, loops, locals_, constants, members, unread, moves)


class Form(NamedTuple):
    text: str
    rule: str


def changes(text: str, with_assertions: bool) -> dict[str, Form]:
    """Name -> form, each text once. The name tells the line, counted from the head of the definition."""
    own, found, seen = Text(text), {}, {text}
    if own.top >= len(own.lines):
        return {}
    for rule in (*RULES, assertions) if with_assertions else RULES:
        for name, new in rule(own):
            if new is None or new in seen:
                continue
            seen.add(new)
            line = next((number for number, (old, other) in enumerate(zip(own.lines, new.splitlines(keepends=True))) if old != other), 0)
            found.setdefault(f"line {line}: {name}", Form(new, rule.__name__))
    return found
