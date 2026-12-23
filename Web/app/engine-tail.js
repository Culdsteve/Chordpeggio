
// ---- appended to the Emscripten output (chordpeggio.js) to make engine.js ----
// engine.js runs in two places: the AudioWorklet (live playback, registerProcessor exists) and the
// export Worker (importScripts, renders MIDI / WAV from a saved song).
var CP_STRING_FNS = { info: 1, state: 1, status: 1, save: 1, apply_preset: 1, roll_all: 1, roll_section: 1, arrangement: 1,
                      sound: 1, fx_preset: 1, section_preset: 1, generate: 1, vary: 1, invert: 1, pattern: 1, style_name: 1,
                      file_name: 1, load_soundfont: 1 };

function cpMakeCaller (M)
{
    function cstr (t)
    {
        var n = M.lengthBytesUTF8 (t) + 1, p = M._malloc (n);
        M.stringToUTF8 (t, p, n);
        return p;
    }
    return function (fn, args)
    {
        var f = M['_cp_' + fn];
        if (typeof f !== 'function') throw new Error ('no function cp_' + fn);
        var temps = [];
        var a = (args || []).map (function (v)
        {
            if (typeof v === 'string') { var p = cstr (v); temps.push (p); return p; }
            if (typeof v === 'boolean') return v ? 1 : 0;
            return v;
        });
        var r = f.apply (null, a);
        temps.forEach (function (p) { M._free (p); });
        return CP_STRING_FNS[fn] ? M.UTF8ToString (r) : r;
    };
}

function cpLoadSoundFont (M, call, buf, name)
{
    var bytes = new Uint8Array (buf);
    var p = M._malloc (bytes.length);
    M.HEAPU8.set (bytes, p);
    var r = call ('load_soundfont', [p, bytes.length, name]);
    M._free (p);
    return r;
}

function cpBytes (M)
{
    var n = M._cp_bytes_len ();
    return M.HEAPU8.slice (M._cp_bytes (), M._cp_bytes () + n).buffer;
}

if (typeof registerProcessor === 'function')
{
    class ChordpeggioProcessor extends AudioWorkletProcessor
    {
        constructor (options)
        {
            super ();
            this.ready = false;
            this.queue = [];
            this.frames = 0;
            var self = this;
            this.port.onmessage = function (e) { self.queue.push (e.data); if (self.ready) self.drain (); };
            ChordpeggioModule ().then (function (M)
            {
                self.M = M;
                self.call = cpMakeCaller (M);
                M._cp_create (sampleRate, 128);
                self.ready = true;
                self.port.postMessage ({ type: 'ready', info: self.call ('info'), sampleRate: sampleRate });
                self.drain ();
            }).catch (function (err) { self.port.postMessage ({ type: 'error', error: String (err && err.stack || err) }); });
        }

        drain ()
        {
            while (this.queue.length)
            {
                var m = this.queue.shift ();
                var reply = { type: 'reply', id: m.id };
                try
                {
                    if (m.fn === 'midi') { this.M._cp_midi (m.args[0], m.args[1], m.args[2]); continue; }
                    if (m.fn === 'soundfont') reply.result = cpLoadSoundFont (this.M, this.call, m.buf, m.name);
                    else reply.result = this.call (m.fn, m.args);
                    if (m.withState) reply.state = this.call ('state');
                }
                catch (err) { reply.error = String (err && err.message || err); }
                if (m.id !== undefined) this.port.postMessage (reply);
            }
        }

        process (inputs, outputs)
        {
            if (! this.ready) return true;
            if (this.queue.length) this.drain ();
            var out = outputs[0];
            var n = out[0].length;
            this.M._cp_process (n);
            var heap = this.M.HEAPF32;
            out[0].set (heap.subarray (this.M._cp_left () >> 2, (this.M._cp_left () >> 2) + n));
            if (out.length > 1) out[1].set (heap.subarray (this.M._cp_right () >> 2, (this.M._cp_right () >> 2) + n));
            this.frames += n;
            if (this.frames >= 2048)   // about 23 times a second: play heads and meters
            {
                this.frames = 0;
                this.port.postMessage ({ type: 'status', status: this.call ('status') });
            }
            return true;
        }
    }
    registerProcessor ('chordpeggio', ChordpeggioProcessor);
}
else if (typeof importScripts === 'function')
{
    // export Worker: { song, soundfont?, kind: 'midi' | 'wav', section }
    self.onmessage = function (e)
    {
        var job = e.data;
        ChordpeggioModule ().then (function (M)
        {
            var call = cpMakeCaller (M);
            M._cp_create (44100, 512);
            if (job.soundfont) cpLoadSoundFont (M, call, job.soundfont, 'GeneralUser-GS.sf2');
            call ('load', [job.song]);
            var n = job.kind === 'midi' ? call ('export_midi') : call ('export_wav', [job.section]);
            var name = call ('file_name');
            if (! n) { self.postMessage ({ ok: false, error: 'Nothing to export: switch a track on first.' }); return; }
            var buf = cpBytes (M);
            self.postMessage ({ ok: true, bytes: buf, name: name }, [buf]);
        }).catch (function (err) { self.postMessage ({ ok: false, error: String (err && err.stack || err) }); });
    };
}
