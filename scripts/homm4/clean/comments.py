"""homm4.clean.comments - which comments the source branch keeps, and in which words.

    // Shortens the number until its text has at most max_length characters.      kept
    //
    // Evidence: the size of the debug build fits ...                             dropped, a whole paragraph

    // Dead in retail (never called): only the editor calls it.                   Never called: only the editor calls it.
    // FLAGGED FOR CLEANUP (accepted for 100%): the closing `return;`. It ...     Ours, not proven: the closing `return;`.
    }; // SIZE(t_army, 0x180)                                                      dropped

A comment is one or several `//` lines in a row, what stands behind code, or a block. It is read by paragraphs, a paragraph by its
sentences. A sentence goes when it has a mark of the work on the source (MARKS): an address, a witness, a name that is ours. If only what
follows a colon or a semicolon has one, the words in front stay. A drawing or a table is kept whole or dropped whole.
"""
from __future__ import annotations

import re
from collections.abc import Iterator
from dataclasses import dataclass, field

from homm4.compile import comment_width
from homm4.core import cpp_tokens

#: What makes a sentence one about the work and not about the game. The rule's name is for `homm4 clean --comments`.
MARKS = tuple((name, re.compile(pattern)) for name, pattern in (
    ("address", r"\b0x[0-9a-f]{6,8}\b"),
    ("offset", r"\bthe size of the class is\b|\(0x[0-9a-f]+ bytes\)"),
    ("tools", r"\bhomm4 |\bdocs/|\bscripts/|\bconfig/"),
    ("debug build", r"\b[Tt]he debug (?:build|map)\b|\bin the numbers of the initializers\b"),
    ("other version", r"\bMac (?:version|reads)\b|\bChinese\b|\b(?:in|the program|English) (?:version )?[12]\.\d\b|\bversions before have\b"),
    ("other version", r"\b(?:not|only|first) in Complete\b|\bNot in Complete\b|\bin Complete it\b|\bComplete does\b"),
    ("name", r"\b[Oo]urs\b|\b[Oo]ur name\b|\b(?:is|are) (?:a guess|guesses)\b|^A guess\b|\bNewer than the debug map\b"),
    ("proof", r"\bnot proven\b|\bNot proven\b|\bno source yet\b|\bEvidence\b|\bspeaks? for\b"),
    ("copies", r"\bno copy of its own\b|\bonly the copies in\b|^Only expanded\b|\bcaller expands\b|\bexpanded in (?:the|both)\b"),
    ("linker", r"\b[Ff]olded with\b|\bLINK\b|\b[Tt]he linker (?:kept the|removed|has dropped)\b|\bthe linker has dropped\b"),
    ("compiler", r"\btuples?\b|\bin a register\b|\bDiffers:|\bwith both compilers\b|\bcompiler evaluates\b|\bmore symbols come before\b"),
))
#: The heading of code that the game does not run -> what a reader of the source gets.
DEAD = re.compile(r"Dead in retail \((never read|never called|never reached|never used|redundant|debug build only)"
                  r"( but by [\w:~]+\(\)[^()]*)?\)")
LABELS = {"never read": "Never read", "never called": "Never called", "never reached": "Unreachable", "never used": "Unused",
          "redundant": "Redundant", "debug build only": "Debug only"}
#: A sentence can begin with a name of the code, in lower case.
NAME = r" [a-z]+_\w"
#: The first sentence of a flagged form says what it is; the rest is the search for the real one. One about the debug build says nothing
#: to a reader: there it is the line below the comment that is ours.
FLAGGED = re.compile(r"^(?:FLAGGED FOR CLEANUP \(accepted for 100%\)|Chosen for the match, not proven): (.+?\.)(?= [A-Z]|" + NAME + "|$)")
CHOSEN = "Ours, not proven: "
#: The same for what stands in the place of something that nobody has.
PLACEHOLDER = re.compile(r"^(?:FLAGGED FOR CLEANUP \(a placeholder\)|PLACEHOLDER \(docs/cleanup/levers\.md\)): (.+?\.)(?= [A-Z]|" + NAME + "|$)")
STAR = re.compile(r"^ *\*(?!/)|^ *$")
#: A sentence that says which part of the form is ours. What stands behind that is the reason.
CHOICE = re.compile(r"^(?P<opening>(?:Evidence: )?(?:[Cc]hosen, n|N)ot proven: )|^(?:Evidence: )?(?P<what>.+?) (?P<verb>is|are) chosen(?:,| and) not proven\b")
EVIDENCE = re.compile(r"^Evidence\b")
SIZE = re.compile(r"^SIZE\([\w:]+, 0x[0-9a-f]+\)(?: with .+)?$")
#: The end of a sentence, and what divides one.
SENTENCE = re.compile(r"(?<=[.!?])\s+(?=[A-Z`\"0-9]|[a-z]+_\w)")
CLAUSE = re.compile(r"(?<=[:;])\s+")
WRAP = comment_width.LIMIT


@dataclass(frozen=True)
class Comment:
    """The comments that belong together: their lines without the slashes."""
    start: int
    end: int
    line: int
    kind: str               # own (whole lines), behind (code in front), block
    column: str             # what stands in front of the slashes; `*` for a block with a star in front of each line
    lines: tuple[str, ...]


@dataclass
class Verdict:
    lines: list[str]                                                    # what stays; empty: the comment goes
    dropped: list[tuple[str, str]] = field(default_factory=list)        # (rule, sentence)
    changed: bool = False


def comments(text: str) -> Iterator[Comment]:
    """The comments of a file, own lines in a row as one."""
    run: list[cpp_tokens.Token] = []

    def finish() -> Comment:
        start = text.rfind("\n", 0, run[0].start) + 1
        return Comment(run[0].start, run[-1].end, text.count("\n", 0, start) + 1, "own", text[start:run[0].start],
                       tuple(token.text[2:] for token in run))

    for token in cpp_tokens.tokens(text):
        if token.kind != "comment":
            continue
        start = text.rfind("\n", 0, token.start) + 1
        own = not text[start:token.start].strip()
        if run and not (own and token.text.startswith("//") and not text[run[-1].end:token.start].strip()
                        and text.count("\n", run[-1].end, token.start) == 1):
            yield finish()
            run = []
        if own and token.text.startswith("//"):
            run.append(token)
        else:
            kind = "behind" if token.text.startswith("//") else "block"
            lines, column = (token.text[2:],) if kind == "behind" else tuple(token.text[2:-2].split("\n")), text[start:token.start]
            if len(lines) > 1 and all(STAR.match(line) for line in lines[1:]):
                lines, column = tuple(STAR.sub("", line) for line in lines), "*"
            yield Comment(token.start, token.end, text.count("\n", 0, start) + 1, kind, column, lines)
    if run:
        yield finish()


def mark(sentence: str) -> str | None:
    """The rule by which a sentence is about the work."""
    return next((name for name, pattern in MARKS if pattern.search(sentence)), None)


def capital(text: str) -> str:
    return text[:1].upper() + text[1:] if re.match(r"[a-z]+\b(?![_(:.])", text) else text


def choice(sentence: str) -> str | None:
    """`!total` is chosen, not proven: the debug build has ... -> `!total` is ours, not proven."""
    if (match := CHOICE.search(sentence)) is None:
        return None
    if match["opening"]:
        return CHOSEN + sentence[match.end():]
    return f"{capital(match['what'])} {match['verb']} ours, not proven" + ("." if sentence.endswith(".") else "")


def sentences(text: str, verdict: Verdict) -> str:
    """The sentences without a mark."""
    kept = []
    for sentence in SENTENCE.split(text):
        if chosen := choice(sentence):
            kept.append(chosen)
            continue
        rule = mark(sentence)
        if rule is None:
            kept.append(sentence)
            continue
        front = []
        for clause in CLAUSE.split(sentence):
            if mark(clause):
                break
            front.append(clause)
        words = " ".join(front)
        verdict.dropped.append((rule, sentence[len(words):].strip()))
        if words:
            kept.append(words.rstrip(":; ") + ("." if sentence.endswith(".") else ""))
    return " ".join(kept)


def headings(text: str) -> str:
    """`Dead in retail (never called):` in a reader's words."""
    text = DEAD.sub(lambda match: LABELS[match[1]] + (match[2] or ""), text)
    return re.sub(rf"^({'|'.join(LABELS.values())}):$", r"\1.", text)


def paragraph(lines: list[str], verdict: Verdict, behind_evidence: bool) -> list[str]:
    """What stays of one paragraph."""
    words = " ".join(line.strip() for line in lines)
    if EVIDENCE.match(words) or (behind_evidence and mark(words)):
        verdict.dropped.append(("evidence", words))
        chosen = " ".join(filter(None, map(choice, SENTENCE.split(words))))
        return wrapped(chosen, lines, verdict) if chosen else []
    if match := FLAGGED.match(words):
        verdict.dropped.append(("flagged", words[match.end():].strip()))
        return wrapped(CHOSEN.strip(": ") + "." if mark(match[1]) else CHOSEN + match[1], lines, verdict)
    if match := PLACEHOLDER.match(words):
        verdict.dropped.append(("flagged", words[match.end():].strip()))
        return wrapped(f"A placeholder: {match[1]}", lines, verdict)
    if any(comment_width.DRAWN.match(line) for line in lines):
        if rule := mark(words):
            verdict.dropped.append((rule, words))
            return []
        if DEAD.search(lines[0]):
            verdict.changed = True
        return [headings(lines[0]), *lines[1:]]
    kept = sentences(headings(words), verdict)
    if kept == words:
        return lines
    verdict.changed = True
    return wrapped(kept, lines, verdict) if kept else []


def wrapped(words: str, lines: list[str], verdict: Verdict) -> list[str]:
    verdict.changed = True
    room = max(WRAP - 8, max(len(line) for line in lines))
    return [f" {line}" for line in comment_width.wrap(words, room, "")]


def judge(comment: Comment) -> Verdict:
    verdict = Verdict([])
    if len(comment.lines) == 1 and SIZE.match(comment.lines[0].strip()):
        verdict.dropped.append(("size", comment.lines[0].strip()))
        verdict.changed = True
        return verdict
    group: list[str] = []
    evidence = False
    for line in [*comment.lines, ""]:
        if line.strip():
            group.append(line)
            continue
        if group:
            before = len(verdict.dropped)
            kept = paragraph(group, verdict, evidence)
            evidence = evidence or any(rule == "evidence" for rule, _ in verdict.dropped[before:])
            if kept:
                verdict.lines += ["", *kept] if verdict.lines else kept
            group = []
    verdict.changed = verdict.changed or bool(verdict.dropped)
    return verdict


def rewritten(comment: Comment, verdict: Verdict) -> str:
    """The text of a comment that stays with other words."""
    if comment.kind == "own":
        return f"\n{comment.column}".join(f"//{line}".rstrip() for line in verdict.lines)
    words = " ".join(line.strip() for line in verdict.lines)
    if comment.kind == "behind":
        return f"// {words}"
    if comment.column == "*":
        return "\n".join(["/*", *(f" *{line}".rstrip() for line in verdict.lines), " */"])
    return "/*" + "\n".join(verdict.lines) + ("\n" if len(comment.lines) > 1 else "") + " */"
