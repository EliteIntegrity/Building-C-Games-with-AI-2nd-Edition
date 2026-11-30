# The check of the game's page, src/app/page.html, in the browser's build.
# It runs the page's own script in Node, as a browser runs it, against
# stand-ins for the page's canvas, its note and the game's script, and
# fails unless the note is hidden once the game says it has started, stays
# hidden at an error from another script, such as an add-on's, and shows
# again, saying the game stopped and that reloading the page plays again,
# when the game's WebAssembly traps in a frame, which Emscripten's runtime
# throws on without calling onAbort or onExit, or when the game's script
# throws, and says the game couldn't start at a trap before it has. It
# also fails when the page holds no script of its own, since a check that
# passes on nothing is telling a lie.
#
# CTest runs it in the web build, with Emscripten's own Node, as
#
#     cmake -D PAGE=src/app/page.html -D NODE=<node> -D WORK=<folder>
#           -P tests/page.cmake
#
# where WORK is a folder for the two scripts it hands Node, the page's and
# its own, written afresh each time, and otherwise a folder of its own in
# the temp folder. Given -D PLANT=ON as well, it first plants a fault in
# the page's script, leaving the errors the game meets as it runs unheard,
# as the page was before, and passes only if it finds exactly the faults
# that leaves. That's how it shows it finds them. Each path may be named in
# full or from wherever the check is run.
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED PAGE OR NOT DEFINED NODE)
    message(FATAL_ERROR "Name the page and Node, with -D PAGE=<page> "
        "-D NODE=<node>")
endif()
if(NOT DEFINED WORK)
    set(WORK "$ENV{TEMP}")
    if(WORK STREQUAL "")
        set(WORK "/tmp")
    endif()
    string(APPEND WORK "/wickstand-page")
endif()
foreach(path IN ITEMS PAGE WORK)
    cmake_path(SET ${path} NORMALIZE "${${path}}")
    cmake_path(ABSOLUTE_PATH ${path} NORMALIZE)
endforeach()

# The page's own script, the one between the first <script> and the
# </script> after it, which loads nothing itself
if(NOT EXISTS "${PAGE}" OR IS_DIRECTORY "${PAGE}")
    message(FATAL_ERROR "There's no page to check: ${PAGE} isn't a file.")
endif()
file(READ "${PAGE}" text)
string(FIND "${text}" "<script>" start)
if(start LESS 0)
    message(FATAL_ERROR "There's nothing to check: ${PAGE} holds no "
        "script of its own.")
endif()
math(EXPR start "${start} + 8")
string(SUBSTRING "${text}" ${start} -1 script)
string(FIND "${script}" "</script>" end)
if(end LESS 0)
    message(FATAL_ERROR "${PAGE}: its script has no end.")
endif()
string(SUBSTRING "${script}" 0 ${end} script)

# The fault planted, on asking: the window's errors heard only as a
# script's that couldn't be loaded, as the page had them before
set(expected "")
if(PLANT)
    set(heard "!stopped && isTheGames(event)")
    string(FIND "${script}" "${heard}" at)
    if(at LESS 0)
        message(FATAL_ERROR "The fault couldn't be planted: the page's "
            "script no longer holds \"${heard}\".")
    endif()
    string(REPLACE "${heard}" "false" script "${script}")
    set(expected
        "the note stays hidden when the game's WebAssembly traps in a frame"
        "the note stays hidden when the game's script throws in a frame"
        "a trap before the game started doesn't say it couldn't start")
endif()

# What Node runs: the page's script in a context of its own, as a page's
# window, with stand-ins for what it reads of the page, and errors raised
# on that window as a browser raises one that no code caught, each made in
# the page's own context, so that it's that context's RuntimeError. The
# trap is a real one, from a WebAssembly function that's only unreachable
set(harness [==[
// Runs a page's own script, named first, as a browser runs it, and prints
// a line beginning "fault:" for each moment its note is wrong.
'use strict';
const fs = require('fs');
const vm = require('vm');
const code = fs.readFileSync(process.argv[2], 'utf8');
const where = 'https://example.test/wickstand/';
const unreachable = [0, 97, 115, 109, 1, 0, 0, 0, 1, 4, 1, 96, 0, 0, 3, 2,
  1, 0, 7, 5, 1, 1, 102, 0, 0, 10, 5, 1, 3, 0, 0, 11];
const trap = '(function () { try { new WebAssembly.Instance(new ' +
  'WebAssembly.Module(new Uint8Array([' + unreachable + ']))).exports.f();' +
  ' } catch (error) { return error; } })()';
const faults = [];

// Returns a page with its script run, its note, its Module, and a way to
// raise an error on its window.
function page() {
  const listeners = [];
  const note = { textContent: '', style: { display: '' } };
  const canvas = { addEventListener() {} };
  const scripts = [{ src: '', tagName: 'SCRIPT' },
                   { src: where + 'index.js', tagName: 'SCRIPT' }];
  const window = {
    navigator: {},
    console: { log() {}, warn() {} },
    addEventListener(type, handler) { listeners.push({ type, handler }); },
    document: {
      getElementById(id) { return id === 'note' ? note : canvas; },
      getElementsByTagName(tag) { return tag === 'script' ? scripts : []; },
    },
  };
  window.window = window;
  const context = vm.createContext(window);
  vm.runInContext(code, context);
  return {
    note,
    module: context.Module,
    raise(made, filename) {
      const error = vm.runInContext(made, context);
      const event = { type: 'error', target: window, error, filename,
                      message: 'Uncaught ' + String(error) };
      for (const listener of listeners) {
        if (listener.type === 'error') {
          listener.handler(event);
        }
      }
    },
  };
}

// Says whether a page's note shows, saying some words.
function says(shown, words) {
  return shown.note.style.display !== 'none' &&
    words.every((word) => shown.note.textContent.includes(word));
}

// Notes a fault unless something holds.
function expect(holds, fault) {
  if (!holds) {
    faults.push(fault);
  }
}

const made = vm.runInContext(trap, vm.createContext({}));
expect(String(made).startsWith('RuntimeError'),
  'the stand-in trap is no trap');
const stopped = ['stopped on an error', 'Reload the page'];

let shown = page();
shown.module.wickstandStarted();
expect(!says(shown, []), 'the note isn\'t hidden once the game starts');
shown.raise('new TypeError("an add-on\'s own")',
  'chrome-extension://an-add-on/content.js');
expect(!says(shown, []), 'the note shows at an error from another script');
shown.raise(trap, where + 'index.js');
expect(says(shown, stopped.concat(['RuntimeError'])),
  'the note stays hidden when the game\'s WebAssembly traps in a frame');

shown = page();
shown.module.wickstandStarted();
shown.raise('new TypeError("Module.x is not a function")',
  where + 'index.js');
expect(says(shown, stopped),
  'the note stays hidden when the game\'s script throws in a frame');

// A trap named by no file of the game's, as some browsers name one, is
// the game's still, since nothing else on the page runs WebAssembly.
shown = page();
shown.raise(trap, where + 'index.js line 1 > WebAssembly.instantiate');
expect(says(shown, ['couldn’t be opened', 'RuntimeError']),
  'a trap before the game started doesn\'t say it couldn\'t start');

for (const fault of faults) {
  console.log('fault: ' + fault);
}
process.exitCode = faults.length ? 1 : 0;
]==])

file(MAKE_DIRECTORY "${WORK}")
file(WRITE "${WORK}/page.js" "${script}")
file(WRITE "${WORK}/harness.js" "${harness}")
execute_process(COMMAND "${NODE}" "${WORK}/harness.js" "${WORK}/page.js"
    WORKING_DIRECTORY "${WORK}"
    RESULT_VARIABLE ended OUTPUT_VARIABLE printed ERROR_VARIABLE errors)
if(NOT ended MATCHES "^[01]$")
    message(FATAL_ERROR "Node couldn't run the page's script (${ended}):\n"
        "${printed}${errors}")
endif()

# The faults Node found, against those expected
string(REGEX MATCHALL "fault: [^\n]*" lines "${printed}")
set(found "")
foreach(line IN LISTS lines)
    string(REGEX REPLACE "^fault: " "" line "${line}")
    list(APPEND found "${line}")
endforeach()
if(NOT found STREQUAL expected)
    list(JOIN found "\n  " found_text)
    list(JOIN expected "\n  " expected_text)
    message(FATAL_ERROR "${PAGE}: the note was wrong.\nFound:\n  "
        "${found_text}\nExpected:\n  ${expected_text}\n${errors}")
endif()
list(LENGTH found count)
if(PLANT)
    message(STATUS "The page's check found the ${count} planted faults")
else()
    message(STATUS "The page's note says what happened, at every moment "
        "tried")
endif()
