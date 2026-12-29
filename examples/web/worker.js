if (typeof CherryAVP === 'undefined') importScripts('cherryavp_web.js');

onmessage = async ({data}) => {
    if (data.kind) {
        try {
            if (data.kind === 'encode') await encode(data);
            else if (data.kind === 'afe') await processAFE(data);
            else if (data.kind === 'resample') await resample(data);
            else await extract(data);
        } catch (error) {
            postMessage({error: error.message});
        }
        return;
    }
    const {file, format, limit, verbose} = data;
    const chunks = [];
    const logs = [];
    let stats, info, total = 0, last = 0;
    function print(line) {
        if (logs.length === 200) logs.shift();
        logs.push(line);
    }
    function frame(pcm, rate, channels, bits, bitrate, index, progress) {
        if (pcm.length) {
            if (info && (rate !== info.rate || channels !== info.channels))
                throw Error('Stream parameters changed');
            info = {rate, channels, bits, bitrate};
            total += pcm.length;
            if (total > 256 * 1024 ** 2) throw Error('PCM exceeds 256 MiB. Set a smaller frame limit.');
            chunks.push(pcm.slice());
        }
        if (verbose) print('Frame #' + index + '  ·  ' + pcm.length + ' bytes  ·  ' + rate + ' Hz  ·  ' + channels + ' ch');
        if (performance.now() - last > 100) {
            postMessage({progress, index});
            last = performance.now();
        }
    }
    try {
        if (!file.size || file.size > 128 * 1024 ** 2) throw Error('Choose a non-empty file up to 128 MiB');
        const mod = await CherryAVP({...self.moduleOptions, print, printErr: print, frame, stats: s => stats = s});
        const data = await file.arrayBuffer();
        const ptr = mod._malloc(data.byteLength);
        if (!ptr) throw Error('Allocation failed');
        mod.HEAPU8.set(new Uint8Array(data), ptr);
        const code = mod.ccall('decode', 'number', ['string','number','number','number'],
                               [format, ptr, file.size, limit]);
        mod._free(ptr);
        if (code || !info) throw Error('Decode failed. Check the file and format.');
        const pcm = new Blob(chunks);
        postMessage({pcm, stats, info, logs});
    } catch (error) {
        postMessage({error: error.message, logs});
    }
};

async function extract({pcm, info: {rate, channels}, kind}) {
    const bark = kind === 'bfcc';
    const width = bark ? 22 : 13;
    const step = Math.round(rate * (bark ? 10 : 20) / 1000);
    const windowMs = bark ? 10 : 30;
    const samples = pcm.size / (2 * channels);
    if (rate < 8000 || rate > 192000 || !Number.isInteger(samples))
        throw Error('Expected complete PCM frames at 8–192 kHz.');
    const frames = Math.floor((samples - Math.round(rate * windowMs / 1000)) / step) + 1;
    if (frames < 1) throw Error('Decode at least ' + windowMs + ' ms of audio first.');
    if (frames * width * 4 > 64 * 1024 ** 2)
        throw Error('Feature matrix exceeds 64 MiB. Reduce the decode frame limit.');
    const values = new Float32Array(frames * width);
    let offset = 0;
    const mod = await CherryAVP({...self.moduleOptions, row(vector) {
        if (vector.length !== width) throw Error('Unexpected coefficient count');
        values.set(vector, offset);
        offset += width;
    }});
    const ptr = mod._malloc(samples * 2);
    if (!ptr) throw Error('Cannot allocate mono buffer');
    try {
        // Copy in chunks to avoid an additional full-size interleaved buffer.
        const mono = new Int16Array(mod.HEAPU8.buffer, ptr, samples);
        for (let start = 0; start < samples; start += 65536) {
            const block = pcm.slice(start * channels * 2, (start + 65536) * channels * 2);
            const src = new Int16Array(await block.arrayBuffer());
            if (channels === 1) {
                mono.set(src, start);
                continue;
            }
            for (let i = 0; i < src.length; i += channels) {
                let sum = 0;
                for (let c = 0; c < channels; c++) sum += src[i+c];
                mono[start + i / channels] = sum / channels;
            }
        }
        const start = performance.now();
        const code = mod._extract(ptr, samples, rate, Number(bark));
        const elapsed = performance.now() - start;
        if (code || offset !== values.length) throw Error(kind + ' extraction failed (' + code + ')');
        const stats = Array.from({length:width}, (_, c) => {
            let min = Infinity, max = -Infinity, mean = 0, sum = 0;
            for (let f = 0; f < frames; f++) {
                const v = values[f * width + c];
                min = Math.min(min, v);
                max = Math.max(max, v);
                const delta = v - mean;
                mean += delta / (f + 1);
                sum += delta * (v - mean);
            }
            return {min, max, mean, variance:sum / frames};
        });
        const length = Math.round(rate * windowMs / 1000);
        const nfft = 2 ** Math.ceil(Math.log2(length));
        const columns = Math.min(frames, 1600);
        const bins = nfft / 2 + 1;
        const out = mod._malloc(columns * bins * 4);
        if (!out) throw Error('Cannot allocate spectrum');
        try {
            if (mod._spectrogram(ptr, length, step, frames, columns, nfft, out))
                throw Error('Spectrum calculation failed');
            const spectrum = new Float32Array(mod.HEAPU8.buffer, out, columns * bins).slice();
            postMessage({kind, values, frames, width, elapsed, step, rate, windowMs,
                         stats, spectrum, columns, bins}, [values.buffer, spectrum.buffer]);
        } finally {
            mod._free(out);
        }
    } finally {
        mod._free(ptr);
    }
}

// Run the native stream demo against the worker's in-memory filesystem.
async function encode({pcm, codec, rate, channels, ext}) {
    const mod = await CherryAVP(self.moduleOptions ? {...self.moduleOptions} : {});
    mod.FS.writeFile('input.pcm', new Uint8Array(await pcm.arrayBuffer()));
    const name = codec + '_' + rate + '.' + ext;
    const start = performance.now();
    const status = mod.callMain([codec, 'input.pcm', name, String(rate), String(channels)]);
    const elapsed = performance.now() - start;
    if (status) throw Error('Encode failed');
    const file = new File([mod.FS.readFile(name)], name, {type:'audio/' + ext});
    postMessage({file, elapsed});
}

async function resample({pcm, rate, channels, bits, target, quality}) {
    const size = (frames, ch, depth) => frames * ch * (depth / 8);
    const frames = pcm.size / size(1, channels, bits);
    if (!frames || !Number.isInteger(frames)) throw Error('Incomplete PCM sample frame');
    const limit = 256 * 1024 ** 2;
    const count = Math.ceil(frames * target.rate / rate);
    if (pcm.size > limit || size(count, target.channels, target.bits) > limit)
        throw Error('PCM exceeds 256 MiB.');
    const mod = await CherryAVP({...self.moduleOptions});
    let ptr = mod._malloc(pcm.size);
    if (!ptr) throw Error('Allocation failed');
    let length = frames;
    let elapsed = 0;
    function convert(bytes, run) {
        if (bytes > limit) throw Error('PCM exceeds 256 MiB.');
        const dst = mod._malloc(bytes);
        if (!dst) throw Error('Allocation failed');
        const start = performance.now();
        const ok = run(dst);
        elapsed += performance.now() - start;
        mod._free(ptr);
        ptr = dst;
        if (!ok) throw Error('Conversion failed');
    }
    function changeChannels() {
        convert(size(length,target.channels,bits), dst =>
            mod._avp_channel_convert_interleaved(channels, target.channels, bits, ptr, dst, length) === 0);
        channels = target.channels;
    }
    function changeDepth() {
        convert(size(length,channels,target.bits), dst =>
            mod._avp_bits_convert_interleaved(bits, target.bits, channels, ptr, dst, length) === 0);
        bits = target.bits;
    }
    try {
        mod.HEAPU8.set(new Uint8Array(await pcm.arrayBuffer()), ptr);
        // Widen before mixing, resample the smaller channel count, then quantize.
        if (bits < target.bits) changeDepth();
        if (channels > target.channels) changeChannels();
        if (rate !== target.rate) {
            convert(size(count,channels,bits), dst =>
                mod._resample(ptr, frames, dst, count, rate, target.rate, channels, bits, quality) === count);
            length = count;
        }
        if (channels < target.channels) changeChannels();
        if (bits > target.bits) changeDepth();
        const bytes = size(count,channels,bits);
        postMessage({pcm:new Blob([mod.HEAPU8.subarray(ptr, ptr + bytes)]), frames, count, elapsed});
    } finally {
        mod._free(ptr);
    }
}

// Measure pipeline latency independently of the scored recording. Otherwise
// searching for the strongest match on the output would bias the correlation.
function afeLatency(mod, rate, aec, ns, agc, delay, hasFar) {
    const frame = rate / 100, frames = 100, length = frames * frame;
    const ptr = mod._malloc(6 * length);
    if (!ptr) throw Error('Allocation failed');
    try {
        const data = new Int16Array(mod.HEAPU8.buffer, ptr, 3 * length);
        data.fill(0);
        let seed = 123;
        // Wait for AEC startup to finish before probing the steady-state path.
        const start = frame * 70, end = start + 4 * frame;
        for (let i=start; i<end; ++i) {
            seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0;
            data[i] = (seed >>> 17) - 16384;
        }
        if (mod._afe_process(ptr, ptr+2*length, ptr+4*length, frames, hasFar ? frames : 0,
            rate, aec, ns, agc, delay) < 0) return null;
        const samples = new Int16Array(mod.HEAPU8.buffer, ptr, 3 * length);
        let lag = null, peak = 0;
        for (let k=0; k<=10*frame; ++k) {
            let dot = 0;
            for (let i=start; i<end; ++i) dot += samples[i] * samples[2*length+i+k];
            if (dot > peak) {
                peak = dot;
                lag = k;
            }
        }
        return lag;
    } finally {
        mod._free(ptr);
    }
}

async function scoreAFE(output, clean, echo, rate, lag) {
    const frame = rate / 100;
    const count = Math.floor((output.length - lag) / frame);
    if (count <= 0) return {};
    const mask = new Uint8Array(count).fill(1);
    const tracks = [];
    for (const [key, file] of [['near',clean], ['echo',echo]]) {
        if (!file) continue;
        const samples = new Int16Array(await file.slice(0, count * frame * 2).arrayBuffer());
        const power = new Float64Array(count);
        let peak = 0;
        for (let f=0, i=0; f<count; ++f) {
            let sum = 0;
            for (let j=0; j<frame; ++j, ++i) sum += samples[i] * samples[i];
            power[f] = sum;
            peak = Math.max(peak, sum);
        }
        if (!peak) continue;
        // With both references, measure only double talk (-30 dB per track).
        for (let f=0; f<count; ++f) if (power[f] <= peak * 0.001) mask[f] = 0;
        tracks.push({key, samples});
    }
    const frames = tracks.length ? mask.reduce((a,b) => a+b, 0) : 0;
    const score = {lag, frames};
    if (!frames) return score;
    const n = frames * frame;
    for (const {key, samples} of tracks) {
        let x=0, y=0, xx=0, yy=0, xy=0;
        for (let f=0; f<count; ++f) {
            if (!mask[f]) continue;
            for (let i=f*frame; i<(f+1)*frame; ++i) {
                const a = samples[i], b = output[i+lag];
                x += a; y += b; xx += a*a; yy += b*b; xy += a*b;
            }
        }
        const vx = xx-x*x/n, vy = yy-y*y/n;
        if (vx > 0 && vy > 0)
            score[key] = Math.max(-1, Math.min(1, (xy-x*y/n) / Math.sqrt(vx*vy)));
    }
    return score;
}

async function processAFE({near, far, clean, echo, rate, aec, ns, agc, delay}) {
    const bytes = rate / 100 * 2; // 10 ms of mono S16LE
    const frames = Math.floor(near.size / bytes);
    const farFrames = Math.min(frames, Math.floor((far?.size || 0) / bytes));
    const size = frames * bytes;
    const mod = await CherryAVP({...self.moduleOptions});
    const input = mod._malloc(size * 2 + farFrames * bytes);
    if (!input) throw Error('Allocation failed');
    const output = input + size;
    const ref = output + size;
    try {
        mod.HEAPU8.set(new Uint8Array(await near.slice(0,size).arrayBuffer()), input);
        if (farFrames)
            mod.HEAPU8.set(new Uint8Array(await far.slice(0,farFrames*bytes).arrayBuffer()), ref);
        const start = performance.now();
        const voice = mod._afe_process(input, ref, output, frames, farFrames, rate, aec, ns, agc, delay);
        const elapsed = performance.now() - start;
        if (voice < 0) throw Error('3A processing failed');
        const pcm = new Blob([mod.HEAPU8.subarray(output, output + size)]);
        const lag = clean || echo ? afeLatency(mod, rate, aec, ns, agc, delay, farFrames > 0) : null;
        // The bypass path after a short playback track has a different delay.
        const scoredSamples = (aec ? farFrames : frames) * (bytes / 2);
        const score = lag == null ? {} : await scoreAFE(
            new Int16Array(mod.HEAPU8.buffer, output, scoredSamples), clean, echo, rate, lag);
        postMessage({pcm, frames, farFrames, elapsed, voice, score});
    } finally {
        mod._free(input);
    }
}
