// The script of the game's own page, for the browser's build, from Chapter
// 24, as docs/WEB.md says. From Part 4's review it's a file of its own,
// which MakePage.cmake puts into index.html where Page.html says.
//
// The page's script, Module.wickdown, is what the platform's browser side,
// BrowserAssets.cpp and BrowserPage.cpp, asks:
//
// - It fetches what the title needs at once, alongside the program: the data
//   and the font, which it writes into the program's own files before the
//   program starts, and the title's painting, which the browser decodes, so
//   the title has it at its first frame.
// - From the title's first frame on, and never before, it fetches what comes
//   later, as the game asks for it, the title's music first, a few at once,
//   pictures before sounds: a sound's or the music's file goes into the
//   program's own files, where the game opens it, and a picture's copy is
//   kept as it came, and decoded by the browser when the canvas asks for it,
//   its pixels kept only until the canvas takes them. From Part 4's review,
//   the platform says after each frame what it showed, so the note to turn
//   a phone, or the list of the data's problems, fetches nothing from later,
//   though its frame puts away how far the download had got; a file that
//   can't be kept is tried again, as one that couldn't be fetched is, and
//   never stops the others; and pixels the canvas stopped asking for, as it
//   stops drawing their picture, are let go after as many frames as the
//   canvas lets a picture go after, the copy as it came kept.
// - At the first click or key while the title waits in the Dark, it starts
//   the page's audio, while the browser is still handling that click, which
//   a browser allows only then, for SDL to play through when the game starts
//   its sound. From Chapter 25, Escape isn't such a key, as the title's rule
//   says, and from Part 4's review, nothing else starts it: not a tap on the
//   note to turn a phone, nor a click on the list of the data's problems.
(function () {
  'use strict';
  var files = WICKDOWN_FILES;
  var canvas = document.getElementById('canvas');
  var loading = document.getElementById('loading');
  var fill = document.getElementById('fill');
  var count = document.getElementById('count');
  var presented = false;
  var titleShown = false;
  var stopped = false;

  // What the last frame showed, as platform::Shows numbers it: something
  // other than the title, the title lit, or the title in the Dark
  var SHOWS_TITLE = 1;
  var SHOWS_TITLE_IN_THE_DARK = 2;
  var showing = 0;

  // How many frames a decoded picture's pixels wait for the canvas to take
  // them, once it stops asking, as many as it draws a picture without
  // letting it go
  var UNCLAIMED_FRAMES = 600;

  // Says why the game couldn't start, in place of how far it had got.
  function fail(why) {
    if (stopped) {
      return;
    }
    stopped = true;
    document.getElementById('bar').style.display = 'none';
    count.textContent = 'Wickdown couldn’t start here: ' + why;
    loading.style.display = '';
  }
  if (typeof WebAssembly !== 'object') {
    fail('this browser can’t run WebAssembly.');
  }

  // How far the download has got: the bytes of what the title needs that
  // have arrived, of all of them, as they arrive, until the title shows.
  var total = files.program.script.size + files.program.wasm.size;
  files.title.forEach(function (file) { total += file.size; });
  var arrived = {};
  function counted(url, bytes) {
    arrived[url] = bytes;
    if (presented || stopped) {
      return;
    }
    var sum = 0;
    for (var name in arrived) {
      sum += arrived[name];
    }
    var part = Math.min(1, sum / total);
    var megabytes = function (n) { return (n / 1048576).toFixed(1); };
    fill.style.width = (part * 100).toFixed(1) + '%';
    count.textContent = Math.floor(part * 100) + '%, ' + megabytes(sum) +
      ' of ' + megabytes(total) + ' MB';
  }

  // Fetches a file whole, counting its bytes as they arrive.
  function fetchCounted(url) {
    return fetch(url).then(function (response) {
      if (!response.ok) {
        throw new Error(url + ' gave ' + response.status);
      }
      if (!response.body || !response.body.getReader) {
        return response.arrayBuffer().then(function (buffer) {
          counted(url, buffer.byteLength);
          return new Uint8Array(buffer);
        });
      }
      var reader = response.body.getReader();
      var pieces = [];
      var got = 0;
      function next() {
        return reader.read().then(function (step) {
          if (step.done) {
            var whole = new Uint8Array(got);
            var at = 0;
            pieces.forEach(function (piece) {
              whole.set(piece, at);
              at += piece.length;
            });
            return whole;
          }
          pieces.push(step.value);
          got += step.value.length;
          counted(url, got);
          return next();
        });
      }
      return next();
    });
  }

  // The folder a path is in, and a picture's type by its file's ending.
  function folderOf(path) {
    return path.substring(0, path.lastIndexOf('/'));
  }
  function typeOf(url) {
    var ending = url.substring(url.lastIndexOf('.') + 1);
    return {png: 'image/png', webp: 'image/webp', jpg: 'image/jpeg'}[ending]
      || 'application/octet-stream';
  }

  // The assets that come later, by the paths the game opens them at, as
  // they come: waiting, asked for, coming, arrived, or never to arrive.
  var assets = {};
  var queue = [];
  var fetching = 0;
  var MOST_AT_ONCE = 6;
  function entryOf(path) {
    if (!assets[path] && files.later[path]) {
      assets[path] = {file: files.later[path], state: 'waiting', tries: 0};
    }
    return assets[path];
  }

  // Fetches what's been asked for, a few at once, once the title has shown.
  function pump() {
    while (titleShown && fetching < MOST_AT_ONCE && queue.length > 0) {
      fetchLater(queue.shift());
    }
  }
  function fetchLater(path) {
    var entry = assets[path];
    entry.state = 'coming';
    ++fetching;
    fetch(entry.file.url).then(function (response) {
      if (!response.ok) {
        var error = new Error(entry.file.url + ' gave ' + response.status);
        error.status = response.status;
        throw error;
      }
      return response.arrayBuffer();
    }).then(function (buffer) {
      if (entry.file.kind === 'picture') {
        entry.blob = new Blob([buffer], {type: typeOf(entry.file.url)});
      } else {
        Module.FS.mkdirTree(folderOf(path));
        Module.FS.writeFile(path, new Uint8Array(buffer));
      }
      entry.state = 'arrived';
    }).then(null, function (error) {
      // From Part 4's review, a file that came but couldn't be kept is
      // caught here too. A file the server hasn't got never comes, and nor
      // does one that failed three times: it's ready, and opening it finds
      // it missing.
      ++entry.tries;
      if (error.status === 404 || entry.tries >= 3) {
        console.warn('Wickdown: ' + entry.file.url + ': ' +
                     (error && error.message ? error.message : error));
        entry.state = 'absent';
        return;
      }
      entry.state = 'asked';
      setTimeout(function () {
        queue.push(path);
        pump();
      }, 1000 * entry.tries);
    }).then(function () {
      // Its place among those fetched at once is given back, whatever
      // happened to it
      --fetching;
      pump();
    });
  }

  // Has the browser decode a picture's copy, keeping its pixels, as red,
  // green, blue and alpha, until the canvas takes them, or from Part 4's
  // review, until it's stopped asking for them, as holding lists.
  var scratch = null;
  var holding = [];
  function decode(entry) {
    entry.decoding = true;
    return createImageBitmap(entry.blob, {premultiplyAlpha: 'none',
                                          colorSpaceConversion: 'none'})
      .then(function (bitmap) {
        var width = bitmap.width;
        var height = bitmap.height;
        if (!scratch) {
          scratch = typeof OffscreenCanvas !== 'undefined'
            ? new OffscreenCanvas(width, height)
            : document.createElement('canvas');
        }
        scratch.width = width;
        scratch.height = height;
        var context = scratch.getContext('2d', {willReadFrequently: true});
        context.clearRect(0, 0, width, height);
        context.drawImage(bitmap, 0, 0);
        if (bitmap.close) {
          bitmap.close();
        }
        // From Part 4's review, pixels the canvas stopped asking for while
        // they were decoded are let go at once
        if (Module.wickdown.frames - entry.askedAt <= UNCLAIMED_FRAMES) {
          entry.pixels = {width: width, height: height,
                          rgba: context.getImageData(0, 0, width, height)
                            .data};
          holding.push(entry);
        }
        scratch.width = 1;
        scratch.height = 1;
      }).catch(function () {
        entry.unreadable = true;
      }).then(function () {
        entry.decoding = false;
      });
  }

  // Lets go of a picture's decoded pixels, keeping its copy as it came.
  function letGo(entry) {
    entry.pixels = null;
    var at = holding.indexOf(entry);
    if (at >= 0) {
      holding.splice(at, 1);
    }
  }

  // What the title needs, fetched at once, alongside the program: the data
  // and the font are written into the program's own files before it
  // starts, and the title's painting is decoded, ready for its first frame.
  var titleReady = Promise.all(files.title.map(function (file) {
    return fetchCounted(file.url).then(function (bytes) {
      if (file.picture) {
        var entry = {file: {url: file.url, size: file.size, kind: 'picture'},
                     state: 'arrived', tries: 0, askedAt: 0,
                     blob: new Blob([bytes], {type: typeOf(file.url)})};
        assets[file.picture] = entry;
        return decode(entry);
      }
      file.bytes = bytes;
    });
  }));

  // The page's audio, started at the first click or key while the title
  // waits in the Dark, while the browser is still handling it, for SDL to
  // play through. From Chapter 25, Escape isn't one of those keys, since a
  // browser doesn't count it as a person's, so the audio would only wait,
  // and the title stays in the Dark at it, as docs/SAME.md says. From Part
  // 4's review, nothing but the title in the Dark starts it, as the last
  // frame said, so a tap on the note to turn a phone starts nothing
  var unlocking = ['pointerdown', 'pointerup', 'mousedown', 'touchend',
                   'keydown'];
  function startAudio(event) {
    var Context = window.AudioContext || window.webkitAudioContext;
    if (showing !== SHOWS_TITLE_IN_THE_DARK || !Context ||
        (event.type === 'keydown' && event.key === 'Escape')) {
      return;
    }
    Module.SDL3 = Module.SDL3 || {};
    if (!Module.SDL3.audioContext) {
      Module.SDL3.audioContext = new Context();
    }
    var audio = Module.SDL3.audioContext;
    var started = function () {
      if (audio.state === 'running') {
        unlocking.forEach(function (type) {
          window.removeEventListener(type, startAudio, true);
        });
      }
    };
    if (audio.state === 'running') {
      started();
    } else if (audio.resume) {
      audio.resume().then(started, function () {});
    }
  }
  unlocking.forEach(function (type) {
    window.addEventListener(type, startAudio, true);
  });

  // The page's own zoom and menus are off, so a press is the game's.
  ['gesturestart', 'gesturechange', 'dblclick', 'contextmenu']
    .forEach(function (type) {
      document.addEventListener(type, function (event) {
        event.preventDefault();
      }, {passive: false});
    });
  document.addEventListener('touchmove', function (event) {
    if (event.touches.length > 1) {
      event.preventDefault();
    }
  }, {passive: false});

  // Emscripten's settings for the program, and the page's script, which
  // the platform's browser side asks.
  window.Module = {
    canvas: canvas,
    print: function (text) { console.log(text); },
    printErr: function (text) { console.warn(text); },
    onAbort: function (what) { fail(String(what)); },
    onExit: function (code) {
      if (code !== 0) {
        fail('it stopped, with code ' + code + '.');
      }
    },

    // The program waits for what the title needs, written into its files.
    // From Part 4's review, a file that can't be written there says why the
    // game couldn't start, as one that couldn't be fetched does.
    preRun: [function () {
      Module.addRunDependency('wickdown-title');
      titleReady.then(function () {
        files.title.forEach(function (file) {
          if (file.path) {
            Module.FS.mkdirTree(folderOf(file.path));
            Module.FS.writeFile(file.path, file.bytes);
            file.bytes = null;
          }
        });
        Module.removeRunDependency('wickdown-title');
      }).then(null, function (error) {
        fail(error && error.message ? error.message : String(error));
      });
    }],

    // The program's WebAssembly, compiled as it arrives, counted.
    instantiateWasm: function (imports, done) {
      var url = files.program.wasm.url;
      var made;
      if (WebAssembly.instantiateStreaming && window.ReadableStream) {
        made = fetch(url).then(function (response) {
          if (!response.ok) {
            throw new Error(url + ' gave ' + response.status);
          }
          var reader = response.body.getReader();
          var got = 0;
          var stream = new ReadableStream({
            pull: function (controller) {
              return reader.read().then(function (step) {
                if (step.done) {
                  controller.close();
                  return;
                }
                got += step.value.length;
                counted(url, got);
                controller.enqueue(step.value);
              });
            }
          });
          return WebAssembly.instantiateStreaming(new Response(stream,
            {headers: {'Content-Type': 'application/wasm'}}), imports);
        });
      } else {
        made = fetchCounted(url).then(function (bytes) {
          return WebAssembly.instantiate(bytes, imports);
        });
      }
      made.then(function (result) {
        done(result.instance, result.module);
      }, function (error) {
        fail(String(error.message || error));
      });
      return {};
    },

    wickdown: {
      // How many frames have been shown, when the first was, and from Part
      // 4's review, when the title's first was.
      frames: 0,
      firstFrameAt: null,
      titleShownAt: null,

      // Whether the asset at this path is ready to open: what the title
      // needs, and any path the page has no file for, at once; what comes
      // later, once it has arrived, or is known never to.
      ready: function (path) {
        var entry = assets[path];
        if (entry) {
          return entry.state === 'arrived' || entry.state === 'absent';
        }
        return !files.later[path];
      },

      // Asks for the asset at this path, a picture ahead of the rest.
      want: function (path) {
        var entry = entryOf(path);
        if (!entry || entry.state !== 'waiting') {
          return;
        }
        entry.state = 'asked';
        if (entry.file.kind === 'picture') {
          queue.unshift(path);
        } else {
          queue.push(path);
        }
        pump();
      },

      // The size of the picture with this name, if it's decoded and
      // waiting, or else nothing, having asked for it or its decoding.
      decoded: function (name) {
        var path = name + '.png';
        var entry = entryOf(path);
        if (!entry || entry.file.kind !== 'picture') {
          return null;
        }
        entry.askedAt = Module.wickdown.frames;
        if (entry.pixels) {
          return [entry.pixels.width, entry.pixels.height];
        }
        if (entry.state === 'waiting') {
          Module.wickdown.want(path);
        } else if (entry.state === 'arrived' && !entry.decoding &&
                   !entry.unreadable) {
          decode(entry);
        }
        return null;
      },

      // The decoded picture with this name, which the page lets go of.
      take: function (name) {
        var entry = assets[name + '.png'];
        var pixels = entry.pixels;
        letGo(entry);
        return pixels;
      },

      // A frame has been shown, which showed this, as platform::Shows
      // numbers it. At the first, how far the download had got is put
      // away. From Part 4's review, only at the title's first may what
      // comes later come, the title's music first, since the first click
      // needs it, and pixels the canvas stopped asking for are let go.
      frameShown: function (shows) {
        var wickdown = Module.wickdown;
        ++wickdown.frames;
        showing = shows;
        if (!presented) {
          presented = true;
          wickdown.firstFrameAt = performance.now();
          if (performance.mark) {
            performance.mark('wickdown-first-frame');
          }
          loading.style.display = 'none';
        }
        if (!titleShown &&
            (shows === SHOWS_TITLE || shows === SHOWS_TITLE_IN_THE_DARK)) {
          titleShown = true;
          wickdown.titleShownAt = performance.now();
          if (performance.mark) {
            performance.mark('wickdown-title-shown');
          }
          setTimeout(function () {
            files.soon.forEach(wickdown.want);
            pump();
          }, 0);
        }
        holding.slice().forEach(function (entry) {
          if (wickdown.frames - entry.askedAt > UNCLAIMED_FRAMES) {
            letGo(entry);
          }
        });
      }
    }
  };

  // The program itself, counted once it's arrived.
  var script = document.createElement('script');
  script.src = files.program.script.url;
  script.async = true;
  script.onload = function () {
    counted(script.src, files.program.script.size);
  };
  script.onerror = function () {
    fail(files.program.script.url + ' couldn’t be loaded.');
  };
  document.body.appendChild(script);
})();
