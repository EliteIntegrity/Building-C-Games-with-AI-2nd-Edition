# Reading C++ an AI Wrote

For the full read, after the quick look. Made from the reads of Wickdown's
content part and Wickstand's rock in Chapter 10 of *Building C++ Games
with AI*. Read each changed function whole, not just its diff, and ask
every line that uses one of these its question.

---

What it points at:
- A reference or a pointer kept in a class, a `std::string_view` or a
  `std::span`: what does it point at, who owns that, and does that outlast
  it? A comment should say.
- A pointer, a reference or an iterator into a `std::vector`: can the
  vector grow, or lose an item, while it's held? If it can, it may point
  at another item, or at nothing.

What it really is:
- A `const char*`: the text ends at the first character whose value is 0,
  and `==` on two of them compares addresses, not text.
- `auto`: what type did the compiler choose, and is it a copy or a
  reference?
- A template: what does each call make it with?
- A function with overloads, or a number that changes type: which version
  does each call reach, and what does the conversion keep?

Who can see it:
- A namespace with no name: only this file can see what's in it, so
  another file can have its own with the same name.
- `inline constexpr` in a header: one copy for the whole program, worked
  out when it compiles.

What's left behind:
- `std::move`: is the moved-from thing read again afterward?
- `mutable`: what does a `const` function change, and can that matter to
  anyone who calls it?

What the library promises:
- Any call whose edges matter: what it does past the end, with nothing to
  work on, or when it fails. Look it up.

---

- The compiler checks types. These questions are about lifetimes, orders
  and edges, which it doesn't check, and which a test reaches only if it
  happens to.
- In a change that claims to change nothing, each answer must be the same
  before and after.
- Ask for plain code in the brief, but don't ban a feature. A reference or
  a view is often the plainest way to say what code does.
- For anything not on this list, ask a fresh session to explain the lines
  to someone who knows C++ up to classes, and to change no file.
