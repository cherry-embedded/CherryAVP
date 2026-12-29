'use strict';
const $ = id => document.getElementById(id);
// Keep English as the default and as the source for static HTML labels.
let chinese = false;
try { chinese = localStorage.getItem('cherryavp.language') === 'zh-CN'; } catch {}
const translations = {
    'Correlation references (optional)':'相关性参考音轨（可选）',
    'Use isolated tracks aligned with the microphone input. These files are only used for scoring.':'请使用与麦克风输入时间对齐的独立音轨，仅用于计算相关性。',
    'Clean near-end speech':'干净近端语音', 'Isolated echo':'独立回声音轨', 'Test signal':'测试信号',
    'CPU time':'CPU 耗时', 'Near-end correlation':'近端相关性', 'Echo correlation':'回声相关性',
    'Aligned delay':'对齐延迟', 'Scored frames':'有效评估帧数',
    'Browser estimates · CPU usage = processing time / audio duration. Near-end correlation is best near 1, echo correlation near 0.':'浏览器估算 · CPU 占用率 = 处理耗时 / 音频时长。近端相关性越接近 1 越好，回声相关性越接近 0 越好。',
    '— indicates a missing reference or insufficient signal. Add isolated tracks under Correlation references.':'— 表示缺少参考音轨或有效信号不足，可在“相关性参考音轨”中添加独立音轨。',
    'Scoring tracks must match the microphone length.':'评估音轨长度须与麦克风输入一致。',
    'Use matching mono S16LE PCM files. Each frame is 10 ms.':'请使用相同采样率的单声道小端有符号 16 位 PCM，每帧 10 ms。',
    'Echo cancellation':'回声消除', 'Delay (ms)':'延迟 (ms)', 'Noise suppression':'降噪', 'Automatic gain':'自动增益',
    'Near end · Microphone':'近端 · 麦克风', 'Far end · Playback reference':'远端 · 播放参考',
    'Run 3A':'运行 3A', '3A processing failed':'3A 处理失败', 'Voice frames':'语音帧',
    'Processing time':'处理耗时', 'Echo cancellation needs a far-end reference.':'开启回声消除需要远端参考音频。',
    'Speech + echo + noise':'语音 + 回声 + 噪声', 'Reference speech':'参考语音',
    'Choose raw PCM (10 ms minimum, 128 MiB maximum).':'请选择至少 10 ms 且不超过 128 MiB 的裸 PCM。',
    'Frames with reference':'有参考信号的帧数', 'Processed':'处理完成',
    'PCM converter':'PCM 格式转换', 'Send to resampler':'发送到重采样', 'Input':'输入', 'Unchanged':'保持原值',
    'Change sample rate, bit depth and channels together or separately.':'可单独或同时转换采样率、位宽和声道数。',
    'Quality':'重采样质量', 'Convert':'转换', 'Converted':'转换完成', 'Conversion results':'转换结果',
    'Conversion time':'转换耗时', 'Conversion failed':'转换失败', 'Using converted PCM':'使用转换后的 PCM',
    'Leave output fields blank to keep the original values.':'输出参数留空表示保持原值。',
    'SpeexDSP uses PCM16 internally for rate changes.':'改变采样率时，SpeexDSP 内部使用 PCM16。',
    'Change at least one output setting.':'请至少修改一个输出参数。', 'PCM exceeds 256 MiB.':'PCM 超过 256 MiB。',
    'Audio encoder':'音频编码器', 'Open raw PCM':'打开裸 PCM', 'Send to encoder':'发送到编码器',
    'Use raw PCM or send PCM from Decoder. Sample rate and channels are preserved.':'导入裸 PCM 或使用解码器输出，保留原始采样率和声道数。',
    'Sample rate (Hz)':'采样率 (Hz)', 'Channels':'声道数', 'Bit depth':'位宽', 'PCM16 size':'PCM16 大小',
    'Drop a .pcm or .raw file here':'将 .pcm 或 .raw 文件拖到这里', 'Headerless interleaved PCM':'无文件头，声道交错排列',
    'Open compressed audio or WAV in Decoder first.':'请先在解码器中打开压缩音频或 WAV 文件。',
    'Incomplete PCM sample frame':'PCM 长度与声道数或位宽不匹配',
    'Using decoded PCM':'使用解码器输出的 PCM', 'Enter the source PCM parameters.':'请填写源 PCM 的参数。',
    'Converted to PCM16 before encoding.':'编码前将转换为 PCM16。',
    'Only the upper 16 bits are encoded and checked.':'仅取高 16 位进行编码和回读校验。',
    'Requires 16 kHz mono':'仅支持 16 kHz 单声道', 'Mono or stereo only':'仅支持单声道或双声道',
    'Codec':'编码格式', 'Sample rate':'采样率', 'Encode':'编码', 'Encoding results':'编码结果',
    'File size':'文件大小', 'Bitrate':'平均码率', 'Encode time':'编码耗时', 'Decode check':'回读检查',
    'Output':'输出', 'Listen':'试听', 'Skipped':'跳过', 'Unsupported rate':'不支持该采样率',
    'Passed':'通过', 'Failed':'失败', 'PCM identical':'PCM 完全一致', 'PCM mismatch':'PCM 不一致',
    'Unexpected PCM length':'回读采样点数异常', 'Encode failed':'编码失败', 'Encoding…':'编码中…', 'Cancel':'取消', 'Cancelled':'已取消',
    'Choose a codec or select All to test every compatible encoder.':'选择编码格式，或选择“全部”测试所有兼容的编码器。',
    'Reduce the input duration or choose one codec.':'请缩短输入音频或选择单个编码器。',
    'Decoder':'解码器', 'Encoder':'编码器', 'Resampler':'重采样', 'EQ':'均衡器', 'Mixer':'混音器',
    'Audio Feature Extraction':'音频特征提取', 'Audio Codec Playground':'音频编解码实验室',
    'Decode audio locally in your browser with CherryAVP.':'使用 CherryAVP 在浏览器中本地解码音频。',
    'Open audio file':'打开音频文件', 'Format':'格式', 'Auto':'自动', 'Frames':'帧数', 'All':'全部',
    'Blank or zero decodes all frames':'留空或填 0 可解码全部帧', 'Decode':'解码',
    'PCM waveform':'PCM 波形', 'Ready':'就绪', 'Decoding…':'解码中…', 'Decoded':'解码完成',
    'Error':'出错', 'Seek':'跳转到播放位置', 'Play or pause':'播放或暂停',
    'Mono':'单声道', 'Stereo':'立体声', ' ch':' 声道', ' bit':' 位', ' frames':' 帧',
    'Decode statistics':'解码统计', 'Decoded frames':'已解码帧数', 'PCM size':'PCM 大小',
    'Memory cost':'内存开销', 'Audio duration':'音频时长', 'Decode time':'解码耗时',
    'CPU usage':'CPU 占用率', 'Decode time / audio duration':'解码耗时 / 音频时长',
    'Console':'控制台', 'Frame logs':'逐帧日志', 'Clear':'清空', 'Load test signal':'加载测试信号',
    'Explore Mel and Bark cepstral coefficients across time.':'观察梅尔倒谱系数和巴克倒谱系数随时间的变化。',
    'Source A':'音源 A', 'Source B':'音源 B', '+ Compare':'+ 对比', 'Remove B':'移除 B',
    'Drop audio or browse files':'拖放音频或选择文件', 'Use decoded audio':'使用已解码音频',
    'Load sample A':'加载样本 A', 'Load sample B':'加载样本 B', 'Choose a test sample':'选择测试样本',
    'Yes':'语音 Yes', 'No':'语音 No', 'Silence':'静音', 'Noise':'噪声',
    'Algorithm':'算法', 'Window':'窗长', 'Hop':'帧移', 'Filter bank':'滤波器组',
    'Coefficients':'系数个数', 'Extract features':'提取特征', 'Processing audio…':'正在处理音频…',
    'Mel cepstral coefficients':'梅尔倒谱系数', 'Bark cepstral coefficients':'巴克倒谱系数',
    'Analysis view':'分析视图', 'Heatmap':'热力图', 'Coefficient curve':'系数曲线',
    'Spectrogram':'频谱图', 'Statistics':'统计数据', 'Normalization':'归一化',
    'Row':'逐行', 'Global':'全局', 'Fixed':'固定范围', 'Minimum':'最小值', 'Maximum':'最大值',
    'Coefficient':'系数', 'Frame index':'帧索引', 'Raw values':'原始值',
    'Source A chart, click to inspect':'音源 A 图表，点击查看帧数据',
    'Source B chart, click to inspect':'音源 B 图表，点击查看帧数据',
    'Shared scale · Raw values':'共用刻度 · 原始值', 'Minimum must be less than maximum.':'最小值必须小于最大值。',
    'Shared row min':'共用行最小值', 'Row min':'行最小值', 'max':'最大值',
    'Raw coefficients · Population variance and standard deviation':'原始系数 · 总体方差和标准差',
    'Coeff.':'系数', 'Source':'音源', 'Mean':'均值', 'Variance':'方差', 'Std. dev.':'标准差',
    'Min':'最小值', 'Max':'最大值', 'Worker failed':'后台任务失败', 'Unknown file format.':'未知文件格式。',
    'Unsupported PCM format':'不支持此 PCM 格式', 'Select a supported format':'请选择支持的格式',
    'Stream parameters changed':'音频流参数发生变化', 'Allocation failed':'内存分配失败',
    'PCM exceeds 256 MiB. Set a smaller frame limit.':'PCM 超过 256 MiB，请减少解码帧数。',
    'Choose a non-empty file up to 128 MiB':'请选择不超过 128 MiB 的非空文件',
    'Decode failed. Check the file and format.':'解码失败，请检查文件和格式。',
    'Expected complete PCM frames at 8–192 kHz.':'需要采样率为 8–192 kHz 的完整 PCM 帧。',
    'Feature matrix exceeds 64 MiB. Reduce the decode frame limit.':'特征矩阵超过 64 MiB，请减少解码帧数。',
    'Unexpected coefficient count':'系数个数异常', 'Cannot allocate mono buffer':'无法分配单声道缓冲区',
    'Cannot allocate spectrum':'无法分配频谱缓冲区', 'Spectrum calculation failed':'频谱计算失败',
    'Extraction failed':'特征提取失败'
};
function t(text) {
    if (!chinese) return text;
    return Object.hasOwn(translations,text) ? translations[text] : text;
}
function errorText(message) {
    if (!chinese) return message;
    return t(message).replace(/^Decode at least (\d+) ms of audio first\.$/, '请先解码至少 $1 ms 的音频。')
        .replace(/^(mfcc|bfcc) extraction failed /, '$1 提取失败 ');
}

// Capture only original UI labels, never filenames, values or native logs.
const labels = [];
const walker = document.createTreeWalker(document.body, NodeFilter.SHOW_TEXT);
while (walker.nextNode()) {
    const node = walker.currentNode;
    const original = node.data;
    const key = original.trim();
    if (Object.hasOwn(translations,key))
        labels.push(() => { node.data = original.replace(key,t(key)); });
}
for (const attr of ['aria-label','title','placeholder']) {
    for (const el of document.querySelectorAll('['+attr+']')) {
        const key = el.getAttribute(attr);
        labels.push(() => el.setAttribute(attr,t(key)));
    }
}

const dynamicLabels = new Map();
function bindText(id, render) {
    dynamicLabels.set(id, render);
    $(id).textContent = render();
}
function applyLanguage() {
    document.documentElement.lang = chinese ? 'zh-CN' : 'en';
    $('language').textContent = chinese ? 'English' : '中文';
    $('language').lang = chinese ? 'en' : 'zh-CN';
    for (const update of labels) update();
    for (const [id,render] of dynamicLabels) $(id).textContent = render();
    document.title = 'CherryAVP · ' + document.querySelector('main > div:not([hidden]) h1').textContent;
    refreshEncLabels();
    stats(currentStats);
    drawMatrix();
}
$('language').onclick = () => {
    chinese = !chinese;
    applyLanguage();
    try { localStorage.setItem('cherryavp.language', document.documentElement.lang); } catch {}
};

const player = $('player'), wave = $('wave');
const paths = {
    upload:'M12 16V3m-5 5 5-5 5 5M3 14v6h18v-6',
    down:'M12 3v13m-5-5 5 5 5-5M3 17v4h18v-4',
    audio:'M9 17V6l11-3v11M9 17a3 3 0 1 1-6 0 3 3 0 1 1 6 0M20 14a3 3 0 1 1-6 0 3 3 0 1 1 6 0',
    bolt:'M14 2 4 14h7l-1 8 10-12h-7z',
    wave:'M2 10v4m5-9v14m5-17v20m5-15v10m5-7v4',
    play:'M7 4v16l13-8z',pause:'M7 5v14M17 5v14',
    terminal:'M4 5l7 7-7 7m9 0h7',
    frames:'M12 2 2 7l10 5 10-5zM2 12l10 5 10-5M2 17l10 5 10-5',
    memory:'M5 5h14v14H5zM9 9h6v6H9zM9 2v3m6-3v3M9 19v3m6-3v3M2 9h3m-3 6h3m14-6h3m-3 6h3',
    clock:'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0M12 6v6l4 2',
    cpu:'M2 12h5l3-9 4 18 3-9h5'
};
function icon(key) {
    return '<svg viewBox="0 0 24 24" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" fill="' +
        (key === 'play' ? 'currentColor' : 'none') + '"><path d="' + paths[key] + '"/></svg>';
}
document.querySelectorAll('[data-icon]').forEach(el => el.innerHTML = icon(el.dataset.icon));
const metrics = [
    ['frames','Decoded frames','frames','#7250ee',''],
    ['bytes','PCM size','wave','#247beb','B'],
    ['memory','Memory cost','memory','#129d83','B'],
    ['duration','Audio duration','clock','#d98912','ms'],
    ['elapsed','Decode time','bolt','#ee4768','ms'],
    ['usage','CPU usage','cpu','#9654e6','%']
];
const number = n => n.toLocaleString('en-US');
let currentStats = null;
function stats(data) {
    currentStats = data;
    document.querySelector('.metrics').innerHTML = metrics.map(([key,title,symbol,color,unit]) => {
        let value = '—', hint = '';
        if (data) {
            const n = data[key];
            hint = number(n) + ' ' + unit;
            value = ['usage','elapsed'].includes(key) ? n.toFixed(2) : number(n);
            if (unit === 'B' && n >= 1024) {
                unit = n >= 1048576 ? 'MiB' : 'KiB';
                value = (n / (unit === 'MiB' ? 1048576 : 1024)).toFixed(2);
            }
        }
        if (key === 'usage') hint += ' · ' + t('Decode time / audio duration');
        return '<div class="metric" title="' + hint + '" style="--c:' + color + '"><b><i>' +
            icon(symbol) + '</i>' + t(title) + '</b><div>' + value + ' <em>' + unit + '</em></div></div>';
    }).join('');
}
function makeWav(blob, rate, channels, bits=16) {
    const align = channels * bits / 8;
    const pad = blob.size % 2;
    const view = new DataView(new ArrayBuffer(44));
    function tag(at, text) {
        for (let i=0; i<text.length; i++) view.setUint8(at+i, text.charCodeAt(i));
    }
    tag(0,'RIFF'); tag(8,'WAVEfmt '); tag(36,'data');
    for (const [at,n] of [[4,blob.size+36+pad],[16,16],[24,rate],[28,rate*align],[40,blob.size]])
        view.setUint32(at,n,true);
    for (const [at,n] of [[20,1],[22,channels],[32,align],[34,bits]])
        view.setUint16(at,n,true);
    return new Blob([view,blob,new Uint8Array(pad)], {type:'audio/wav'});
}
function testSignal() {
    const rate = 44100;
    const samples = new Int16Array(rate * 12);
    for (let i=0; i<samples.length; i++) {
        const t = i/rate, phase = 2*Math.PI*(160*t+17*t*t);
        const env = Math.sin(Math.PI*t/12)**0.4 * (0.59+0.25*Math.sin(t*4)+0.14*Math.cos(t*9));
        samples[i] = 12000*env*(Math.sin(phase)+0.34*Math.sin(phase*2.01)+0.22*Math.sin(phase*3.13));
    }
    return new File([makeWav(new Blob([samples]),rate,1)], 'Frequency sweep.wav');
}
let file, worker, peaks = [], seconds = 0;
function timestamp(t) {
    return [Math.floor(t/60), Math.floor(t%60)].map(v => String(v).padStart(2,'0')).join(':');
}
function draw() {
    const w = wave.clientWidth, h = wave.clientHeight;
    const scale = window.devicePixelRatio;
    wave.width = w*scale; wave.height = h*scale;
    const ctx = wave.getContext('2d');
    ctx.scale(scale,scale);
    const mid = (h-24)/2, ticks = w<500 ? 4 : 6;
    const gradient = ctx.createLinearGradient(0,0,w,0);
    ['#5ddbea','#6ca3ff','#9d81ff','#d57bff','#ff739e'].forEach((c,i)=>gradient.addColorStop(i/4,c));
    ctx.font='11px monospace';
    for (let i=0;i<=ticks;i++) {
        const x = i*w/ticks;
        ctx.fillStyle='#ffffff12'; ctx.fillRect(x,0,1,mid*2);
        ctx.fillStyle='#a8a8c1'; ctx.textAlign=i===0?'left':i===ticks?'right':'center';
        ctx.fillText(timestamp(seconds*i/ticks),x,h-3);
    }
    ctx.fillStyle=gradient;
    for(let x=0;x<w;x+=4) {
        let peak=0;
        for(let j=Math.floor(x/w*peaks.length);j<(x+4)/w*peaks.length;j++) peak=Math.max(peak,peaks[j]||0);
        const a = Math.max(1,mid*peak);
        ctx.fillRect(x,mid-a,2.6,a*2);
    }
    const fraction = seconds ? player.currentTime/seconds : 0;
    wave.setAttribute('aria-valuenow',Math.round(fraction*100));
    ctx.fillStyle='white'; ctx.fillRect(fraction*w,0,1.5,mid*2);
    $('time').textContent=timestamp(player.currentTime)+' / '+timestamp(seconds);
}
function reset() {
    sourcePCM = null;
    $('rsReuse').disabled = $('toResampler').disabled = $('toEncoder').disabled = $('encReuse').disabled = $('useDecoder').disabled = true;
    worker?.terminate(); worker=null;
    player.pause(); player.removeAttribute('src'); player.load();
    for(const link of [$('pcm'),$('wav')]) {
        if(link.href) URL.revokeObjectURL(link.href);
        link.removeAttribute('href');
    }
    $('play').disabled=true;
    bindText('meta', () => '');
    $('logs').textContent='';
    $('error').hidden=true;
    bindText('state', () => t('Ready'));
    $('run').disabled=false;
    peaks=[]; seconds=0; stats(null); draw();
}
async function show({pcm,info,stats:result}, job) {
    const {rate,channels,bits,bitrate}=info;
    const samples = new Int16Array(await pcm.arrayBuffer());
    if (job !== worker) return;
    if (!rate || !channels || bits!==16) throw Error('Unsupported PCM format');
    seconds=samples.length/channels/rate;
    const stride=Math.ceil(samples.length/4096);
    let max=1;
    for(let i=0;i<samples.length;i+=stride) {
        let peak=0;
        for(let j=i;j<Math.min(samples.length,i+stride);j++) peak=Math.max(peak,Math.abs(samples[j]));
        max=Math.max(max,peak);
        peaks.push(peak);
    }
    peaks=peaks.map(v=>v/max);
    bindText('meta', () => [number(rate)+' Hz',channels===1?t('Mono'):channels===2?t('Stereo'):channels+t(' ch'),bits+t(' bit'),
        bitrate?bitrate+' kbps':''].filter(Boolean).join('   ·   '));
    for(const ext of ['pcm','wav']) {
        $(ext).href=URL.createObjectURL(ext==='pcm'?pcm:makeWav(pcm,rate,channels));
        $(ext).download=file.name.replace(/\.[^.]*$/,'')+'.'+ext;
    }
    player.src=$('wav').href;
    $('play').disabled=false;
    bindText('state', () => t('Decoded'));
    stats(result); draw();
    sourcePCM = {pcm, info};
    $('rsReuse').disabled = $('toResampler').disabled = $('toEncoder').disabled = $('encReuse').disabled = $('useDecoder').disabled = false;
}
const formats = 'wav mp3 aac m4a flac alac caf amr ogg opus vorbis'.split(' ');
for(const f of formats) $('format').add(new Option(f.toUpperCase(),f));
function selectFile(next) {
    if (!next) return;
    reset(); file=next;
    $('name').textContent=file.name;
    $('size').textContent=(file.size/1048576).toFixed(2)+' MiB  ·  '+file.name.split('.').pop().toUpperCase();
    $('format').value='';
}
function fail(message) {
    worker?.terminate(); worker=null;
    bindText('state', () => t('Error'));
    $('error').hidden = false;
    bindText('error', () => errorText(message));
    $('run').disabled=false;
}
function guessFormat(input) {
    const ext = input.name.split('.').pop().toLowerCase();
    return {awb:'amr',oga:'ogg'}[ext] || ext;
}
function run() {
    if (!$('limit').reportValidity()) return;
    reset();
    const format=$('format').value || guessFormat(file);
    if (!formats.includes(format)) return fail('Select a supported format');
    bindText('state', () => t('Decoding…'));
    $('run').disabled=true;
    const job=worker=new Worker(window.workerURL || 'worker.js');
    job.onerror=e=>fail(e.message || 'Worker failed');
    job.onmessage=async ({data})=>{
        if(job!==worker) return;
        if(data.progress!==undefined) {
            bindText('state', () => Math.floor(data.progress*100)+'% · '+data.index+t(' frames'));
            return;
        }
        job.terminate();
        $('logs').textContent=data.logs.join('\n');
        $('logs').scrollTop=$('logs').scrollHeight;
        if(data.error) return fail(data.error);
        try {
            await show(data,job);
            if(job===worker) $('run').disabled=false;
        } catch(e) {
            if(job===worker) fail(e.message);
        }
    };
    job.postMessage({file,format,limit:Number($('limit').value),verbose:$('verbose').checked});
}
$('browse').onclick=()=>$('input').click();
$('input').onchange=e=>{selectFile(e.target.files[0]); e.target.value='';};
window.ondragover=e=>e.preventDefault();
window.ondrop=e=>{
    e.preventDefault();
    const next = e.dataTransfer.files[0];
    if (!$('afe').hidden) {
        if (next) selectAFE(['far','clean','echo'].find(side => e.target.closest('#'+side+'Row')) || 'near', next);
    } else if (!$('encoder').hidden) selectEncoder(next);
    else if (!$('resampler').hidden) selectResampler(next);
    else if ($('features').hidden) selectFile(next);
    else if (next) setFeatureSource(next, null, e.target.closest('#second') ? 1 : 0);
};
$('run').onclick=run;
$('clear').onclick=()=>{ $('logs').textContent=''; $('error').hidden=true; };
$('play').onclick=()=>player.paused?player.play().catch(e=>$('logs').textContent+='\n'+e.message):player.pause();
player.onplay=player.onpause=()=>$('play').innerHTML=icon(player.paused?'play':'pause');
player.ontimeupdate=window.onresize=draw;
wave.onclick=e=>{if(seconds) player.currentTime=seconds*e.offsetX/wave.clientWidth;};
wave.onkeydown=e=>{
    if(seconds && ['ArrowLeft','ArrowRight'].includes(e.key))
        player.currentTime+=e.key==='ArrowLeft'?-1:1;
};
$('demo').onclick=()=>{
    selectFile(testSignal());
    $('limit').value='';
    run();
};

let sourcePCM, comparing = false, view = 'heatmap';
const sources = [{}, {}];
function activeSources() {
    return sources.slice(0, comparing ? 2 : 1);
}
const modes = document.querySelectorAll('[data-mode]');
for (const button of modes) {
    button.onclick = () => { location.hash = button.dataset.mode; };
}

function showPage() {
    const features = location.hash === '#features';
    $('features').hidden = !features;
    const encoder = location.hash === '#encoder';
    $('encoder').hidden = !encoder;
    const resampler = location.hash === '#resampler';
    $('resampler').hidden = !resampler;
    const afe = location.hash === '#afe';
    $('afe').hidden = !afe;
    $('decoder').hidden = features || encoder || resampler || afe;
    if (!afe) for (const audio of afePlayers) audio.pause();
    if (!resampler) $('rsPlayer').pause();
    if (!encoder) $('encPlayer').pause();
    for (const item of modes) {
        item.setAttribute('aria-pressed', String(!$(item.dataset.mode).hidden));
    }
    document.title = 'CherryAVP · ' + document.querySelector('main > div:not([hidden]) h1').textContent;
    if (afe) {
        player.pause();
        if (!afeSources.near && !afeSources.far) loadAFEDemo();
    } else if (resampler) {
        player.pause();
        if (sourcePCM && (!rsSource || (rsSource.decoded && rsSource.pcm !== sourcePCM.pcm))) selectResampler(file, sourcePCM);
    } else if (encoder) {
        player.pause();
        if (sourcePCM && (!encSource || (encSource.decoded && encSource.pcm !== sourcePCM.pcm))) selectEncoder(file, sourcePCM);
    } else if (features) {
        player.pause();
        if (!sources[0].file) setFeatureSource(sourcePCM ? file : testSignal(), sourcePCM);
        else drawMatrix();
    } else if (!file) {
        $('demo').click();
    } else {
        draw();
    }
    window.scrollTo(0, 0);
}

function sampleFile(key) {
    const bytes = Uint8Array.from(atob(window.testSamples[key]), c => c.charCodeAt(0));
    return new File([bytes], key + '_1000ms.wav', {type:'audio/wav'});
}

function setFeatureSource(next, decoded = null, index = 0, sample = '') {
    sources[index].job?.terminate();
    sources[index] = {file:next, decoded};
    $(index ? 'nameB' : 'featureName').textContent = next.name;
    $(index ? 'sampleB' : 'sampleA').value = sample;
    refreshFeatures();
}

for (const i of [0,1]) {
    const select = $(i ? 'sampleB' : 'sampleA');
    select.add(new Option('', ''));
    select.options[0].disabled = true;
    for (const key of Object.keys(window.testSamples)) select.add(new Option('', key));
    labels.push(() => {
        for (const option of select.options) {
            const key = option.value;
            option.text = key ? t(key[0].toUpperCase()+key.slice(1))+' · 1 s' : t('Choose a test sample');
        }
    });
    select.onchange = () => setFeatureSource(sampleFile(select.value), null, i, select.value);
    const input = $(i ? 'inputB' : 'featureInput');
    $(i ? 'browseB' : 'featureBrowse').onclick = () => input.click();
    input.onchange = () => {
        if (input.files.length) setFeatureSource(input.files[0], null, i);
        input.value = '';
    };
}

$('compare').onclick = () => {
    comparing = !comparing;
    $('compare').setAttribute('aria-pressed', String(comparing));
    bindText('compare', () => t(comparing ? 'Remove B' : '+ Compare'));
    $('second').hidden = !comparing;
    if (comparing && !sources[1].file) {
        const key = $('sampleA').value === 'noise' ? 'yes' : 'noise';
        setFeatureSource(sampleFile(key), null, 1, key);
    } else refreshFeatures();
};
$('featureDemo').onclick = () => setFeatureSource(testSignal());
$('useDecoder').onclick = () => setFeatureSource(file, sourcePCM);
$('algorithm').onchange = () => refreshFeatures();
$('extract').onclick = () => refreshFeatures(true);

function refreshFeatures(force = false) {
    const mode = $('algorithm').value;
    const bark = mode === 'bfcc';
    $('windowSize').textContent = bark ? '10 ms' : '30 ms';
    $('hopSize').textContent = bark ? '10 ms' : '20 ms';
    $('filters').textContent = bark ? '22 Bark' : '40 Mel';
    $('dimensions').textContent = bark ? '22' : '13';
    bindText('featureTitle', () => mode.toUpperCase() + ' · ' + t(bark ? 'Bark cepstral coefficients' : 'Mel cepstral coefficients'));
    $('matrix').hidden = true;
    $('extract').disabled = true;
    bindText('featureStatus', () => t('Processing audio…'));
    $('binB').hidden = !comparing;
    for (const id of ['bin','binB']) {
        if ($(id).href) URL.revokeObjectURL($(id).href);
        $(id).removeAttribute('href');
    }
    for (const source of sources) {
        source.job?.terminate();
        source.job = null;
        if (force || source.result?.kind !== mode) source.result = null;
    }
    processNext();
}

// Process one source at a time to limit peak WASM memory.
function processNext() {
    const list = activeSources();
    const index = list.findIndex(s => !s.result);
    if (index < 0) {
        $('extract').disabled = false;
        showResults(list);
        return;
    }
    const source = list[index];
    const format = guessFormat(source.file);
    function failSource(message) {
        bindText('featureStatus', () => t(index ? 'Source B' : 'Source A') + ': ' + errorText(message));
        $('extract').disabled = false;
    }
    if (!source.decoded && !formats.includes(format))
        return failSource('Unknown file format.');
    const job = source.job = new Worker(window.workerURL || 'worker.js');
    job.onerror = e => {
        if (job === source.job) failSource(e.message || 'Extraction failed');
        job.terminate();
    };
    job.onmessage = ({data}) => {
        if (job !== source.job || data.progress !== undefined) return;
        job.terminate();
        source.job = null;
        if (data.error) return failSource(data.error);
        if (data.pcm) source.decoded = {pcm:data.pcm, info:data.info};
        else source.result = data;
        processNext();
    };
    job.postMessage(source.decoded ? {...source.decoded, kind:$('algorithm').value} :
        {file:source.file, format, limit:0});
}

function showResults(list) {
    const width = list[0].result.width;
    const selected = Number($('coefficient').value);
    $('coefficient').replaceChildren();
    for (let c=0; c<width; c++) $('coefficient').add(new Option('C'+c, c));
    $('coefficient').selectedIndex = selected < width ? selected : 0;
    const summaries = list.map(({result:r,file},i) => {
        const link = $(i ? 'binB' : 'bin');
        link.href = URL.createObjectURL(new Blob([r.values], {type:'application/octet-stream'}));
        link.download = file.name.replace(/\.[^.]*$/, '') + '.' + r.kind + '.bin';
        const tag = comparing ? (i ? 'B · ' : 'A · ') : '';
        const prefix = tag + file.name + ' · ' + number(r.rate) + ' Hz · ';
        bindText(i ? 'paramsB' : 'params', () => prefix + t('Mono'));
        return tag + number(r.frames) + ' frames × ' + width + ' · ' + r.elapsed.toFixed(2) + ' ms';
    });
    $('bin').lastChild.textContent = comparing ? 'BIN A' : 'Float32 BIN';
    bindText('featureStatus', () => summaries.join('   /   ').replaceAll(' frames', t(' frames')));
    $('frame').max = Math.max(...list.map(s=>s.result.frames))-1;
    $('matrix').hidden = false;
    $('matrix').classList.toggle('dual',comparing);
    inspectFrame(0);
    drawMatrix();
}

const left = 45, bottom = 22;
function duration(r) { return r.frames*r.step/r.rate; }
function timeSpan() { return Math.max(...activeSources().map(s=>duration(s.result))); }

function inspectFrame(index) {
    if (!Number.isInteger(index) || index<0 || index>Number($('frame').max)) return;
    const list = activeSources();
    const base = list.reduce((a,b)=>duration(a.result)>=duration(b.result)?a:b).result;
    const time = index*base.step/base.rate;
    $('frame').value = index;
    $('position').textContent = '/ '+number(Number($('frame').max))+' · '+time.toFixed(4)+' s';
    const cursor = (index+0.5)*base.step/base.rate/timeSpan()*100+'%';
    $('cursor').style.left = $('cursorB').style.left = cursor;
    const rows = list.map(({result:r}) => {
        const f = Math.round(time*r.rate/r.step);
        return r.values.subarray(f*r.width,(f+1)*r.width);
    });
    $('coeffs').innerHTML = Array.from({length:base.width}, (_,c) =>
        '<span><em>C'+c+'</em>'+rows.map((row,i) =>
            '<strong class="'+(i?'bColor':'aColor')+'">'+(comparing?(i?'B ':'A '):'')+
            (row.length ? row[c].toFixed(4) : '—')+'</strong>').join('')+'</span>').join('');
}
$('frame').oninput = () => inspectFrame($('frame').valueAsNumber);
for (const canvas of [$('heat'),$('heatB')]) {
    canvas.onclick = e => {
        const x = (e.offsetX-left)/(canvas.clientWidth-left);
        const max = Number($('frame').max);
        inspectFrame(Math.max(0, Math.min(max, Math.floor(x*(max+1)))));
    };
}

function showStatistics(results) {
    const headers = ['Coeff.', 'Source', 'Mean', 'Variance', 'Std. dev.', 'Min', 'Max'];
    let html = '<p>'+t('Raw coefficients · Population variance and standard deviation')+'</p>'+
        '<table><thead><tr>'+headers.map(h=>'<th>'+t(h)+'</th>').join('')+'</tr></thead><tbody>';
    for (let c=0; c<results[0].width; c++) {
        results.forEach((r,i) => {
            const {mean,variance,min,max} = r.stats[c];
            html += '<tr><td>C'+c+'</td><td class="'+(i?'bColor':'aColor')+'">'+(i?'B':'A')+'</td>'+
                [mean,variance,Math.sqrt(variance),min,max].map(v=>'<td>'+v.toFixed(4)+'</td>').join('')+'</tr>';
        });
    }
    $('statistics').innerHTML = html+'</tbody></table>';
}

function palette() {
    const canvas = document.createElement('canvas');
    canvas.width = 256;
    canvas.height = 1;
    const ctx = canvas.getContext('2d');
    const gradient = ctx.createLinearGradient(0,0,256,0);
    ['#252353','#5751b5','#ce579f','#ff9774','#ffe9a3'].forEach((v,i)=>gradient.addColorStop(i/4,v));
    ctx.fillStyle = gradient;
    ctx.fillRect(0,0,256,1);
    return ctx.getImageData(0,0,256,1).data;
}
const colors = palette();
function ranges(results) {
    const mode = $('norm').value;
    const low = $('low').valueAsNumber, high = $('high').valueAsNumber;
    if (mode === 'Fixed') {
        if (!(low < high)) return null;
        return results[0].stats.map(()=>[low,high]);
    }
    const all = results.flatMap(r=>r.stats);
    return results[0].stats.map((_,c)=>{
        const stats = mode==='Row' ? results.map(r=>r.stats[c]) : all;
        return [Math.min(...stats.map(s=>s.min)),Math.max(...stats.map(s=>s.max))];
    });
}

function drawChart(canvas, r, limits, nyquist, lineColor) {
    const w = canvas.clientWidth-left, h = canvas.clientHeight-bottom;
    if (w<=0 || h<=0) return;
    const scale = window.devicePixelRatio;
    canvas.width = canvas.clientWidth*scale;
    canvas.height = canvas.clientHeight*scale;
    const ctx = canvas.getContext('2d');
    ctx.scale(scale,scale);
    ctx.font = '11px monospace';
    ctx.fillStyle = '#cccde0';
    const span = timeSpan(), length = w*duration(r)/span;
    const ticks = w<450 ? 3 : 6;
    for (let i=0; i<=ticks; i++) {
        ctx.textAlign = i===0?'left':i===ticks?'right':'center';
        ctx.fillText(Number((span*i/ticks).toFixed(3))+'s',left+w*i/ticks,h+17);
    }
    ctx.textAlign = 'left';
    if (!limits) return;
    if (view === 'curve') {
        const c = Number($('coefficient').value);
        const [min,max] = limits[c];
        const pad = (max-min)*0.06 || 1;
        for (let i=0; i<=4; i++) {
            const y = i*h/4;
            ctx.fillText((max+pad-(max-min+2*pad)*i/4).toFixed(1),0,Math.max(10,Math.min(h,y+4)));
            ctx.fillStyle = '#ffffff18';
            ctx.fillRect(left,y,w,1);
            ctx.fillStyle = '#cccde0';
        }
        ctx.strokeStyle = lineColor;
        ctx.lineWidth = 2;
        ctx.beginPath();
        for (let f=0; f<r.frames; f++) {
            const y = h*(max+pad-r.values[f*r.width+c])/(max-min+2*pad);
            ctx.lineTo(left+length*(f+0.5)/r.frames,y);
            if (r.frames===1) ctx.arc(left+length/2,y,2,0,Math.PI*2);
        }
        ctx.stroke();
        return;
    }

    const spectrum = view==='spectrum';
    const rows = spectrum ? r.bins : r.width;
    const columns = spectrum ? r.columns : r.frames;
    const values = spectrum ? r.spectrum : r.values;
    const cols = Math.max(1, Math.min(columns,Math.ceil(length*scale)));
    const height = spectrum ? h*r.rate/(2*nyquist) : h;
    const buffer = document.createElement('canvas');
    buffer.width = cols;
    buffer.height = rows;
    const raster = buffer.getContext('2d');
    const pixels = raster.createImageData(cols,rows);
    for (let c=0;c<rows;c++) {
        const [min,max] = spectrum ? [-100,0] : limits[c];
        for (let x=0;x<cols;x++) {
            const value = values[Math.floor(x*columns/cols)*rows+c];
            const t = max===min ? 0.5 : Math.min(1,Math.max(0,(value-min)/(max-min)));
            const i = 4*Math.round(t*255);
            pixels.data.set(colors.subarray(i,i+4), 4*((rows-c-1)*cols+x));
        }
        if (!spectrum && (rows<16 || c%2===0 || c===rows-1))
            ctx.fillText('C'+c,0,h*(1-(c+0.5)/rows)+4);
    }
    if (spectrum) {
        for (let i=0;i<=4;i++)
            ctx.fillText(Number((nyquist*i/4000).toFixed(2))+'k',0,Math.max(10,Math.min(h,h*(1-i/4)+3)));
    }
    raster.putImageData(pixels,0,0);
    ctx.imageSmoothingEnabled = spectrum;
    ctx.drawImage(buffer,left,h-height,length,height);
}

function drawMatrix() {
    if ($('matrix').hidden || $('features').hidden) return;
    const results = activeSources().map(s=>s.result);
    $('charts').hidden = view==='stats';
    $('statistics').hidden = view!=='stats';
    if (view==='stats') return showStatistics(results);
    $('plotB').hidden = !comparing;
    $('curveLabel').hidden = view!=='curve';
    $('normLabel').hidden = view!=='heatmap';
    $('limits').hidden = view!=='heatmap' || $('norm').value!=='Fixed';
    const limits = view==='heatmap' ? ranges(results) : results[0].stats.map((_,c)=>
        [Math.min(...results.map(r=>r.stats[c].min)),Math.max(...results.map(r=>r.stats[c].max))]);
    const legend = $('legend');
    if (view==='curve') legend.textContent = t(comparing ? 'Shared scale · Raw values' : 'Raw values');
    else if (view==='spectrum') legend.innerHTML = 'kHz · −100 <i></i> 0 dBFS';
    else if (!limits) legend.textContent = t('Minimum must be less than maximum.');
    else if ($('norm').value==='Row') legend.innerHTML = t(comparing?'Shared row min':'Row min')+' <i></i> '+t('max');
    else legend.innerHTML = limits[0][0].toFixed(2)+' <i></i> '+limits[0][1].toFixed(2);
    const nyquist = Math.max(...results.map(r=>r.rate/2));
    results.forEach((r,i)=>drawChart($(i?'heatB':'heat'),r,limits,nyquist,i?'#ff85ad':'#75d8ff'));
}
for (const button of document.querySelectorAll('[data-view]')) {
    button.onclick = () => {
        view = button.dataset.view;
        for (const item of document.querySelectorAll('[data-view]'))
            item.setAttribute('aria-pressed',String(item===button));
        drawMatrix();
    };
}
for (const id of ['norm','low','high','coefficient']) $(id).oninput = drawMatrix;
window.addEventListener('resize',drawMatrix);
window.addEventListener('hashchange',showPage);

// Each invocation owns its WASM heap and in-memory files.
let encSource, encTask;
const encURLs = [];
function audioJob(data, signal) {
    return new Promise((resolve, reject) => {
        signal.throwIfAborted();
        const job = new Worker(window.workerURL || 'worker.js');
        const abort = () => finish({error:'Cancelled'});
        function finish(result) {
            job.terminate();
            signal.removeEventListener('abort', abort);
            if (result.error) reject(Error(result.error));
            else resolve(result);
        }
        signal.addEventListener('abort', abort);
        job.onerror = e => finish({error:e.message || 'Worker failed'});
        job.onmessage = ({data}) => {
            if (data.progress === undefined) finish(data);
        };
        job.postMessage(data);
    });
}

function labelEncRow(row) {
    const headings = $('encRows').parentNode.tHead.rows[0].cells;
    for (const cell of row.cells) cell.dataset.label = headings[cell.cellIndex].textContent;
}
function refreshEncLabels() {
    for (const row of $('encRows').rows) labelEncRow(row);
    for (const cell of $('encRows').querySelectorAll('[data-result]')) {
        cell.textContent = cell.className==='skip' ? t('Skipped')+' · '+t(cell.dataset.result) :
            errorText(cell.dataset.result);
    }
    for (const button of $('encRows').querySelectorAll('button')) {
        button.title = t('Listen');
        button.setAttribute('aria-label', t('Listen'));
    }
}

function clearEncoder() {
    encTask?.abort();
    encTask = null;
    $('encPlayer').pause();
    $('encPlayer').removeAttribute('src');
    $('encPlayer').load();
    $('encPreview').hidden = true;
    encURLs.splice(0).forEach(url => URL.revokeObjectURL(url));
    $('encRows').replaceChildren();
    $('encHint').hidden = false;
    $('encState').className = '';
    bindText('encState', () => t('Ready'));
    bindText('encRun', () => t('Encode'));
}

const encFields = ['encRate','encChannels','encBits'];
function updateEncParams() {
    clearEncoder();
    const bits = Number($('encBits').value);
    bindText('encNote', () => t(bits > 16 ? 'Only the upper 16 bits are encoded and checked.' :
        bits === 8 ? 'Converted to PCM16 before encoding.' :
        encSource?.converted ? 'Using converted PCM' : encSource?.decoded ? 'Using decoded PCM' : 'Enter the source PCM parameters.'));
}
function selectEncoder(input, decoded) {
    if (!input) return;
    if (!decoded && !/\.(pcm|raw)$/i.test(input.name)) {
        clearEncoder();
        $('encState').className = 'fail';
        bindText('encState', () => t('Open compressed audio or WAV in Decoder first.'));
        return;
    }
    const pcm = decoded ? decoded.pcm : input;
    encSource = {pcm, decoded:!!decoded && !decoded.converted, converted:decoded?.converted};
    bindText('encName', () => decoded ? input.name.replace(/\.[^.]*$/, '') + '.pcm' : input.name);
    bindText('encInfo', () => (pcm.size / 1048576).toFixed(2)+' MiB · '+t('Headerless interleaved PCM'));
    for (const id of encFields) $(id).disabled = !!decoded;
    if (decoded) {
        $('encRate').value = decoded.info.rate;
        $('encChannels').value = decoded.info.channels;
        $('encBits').value = decoded.info.bits;
    }
    $('encRun').disabled = false;
    updateEncParams();
}
bindText('encName', () => t('Drop a .pcm or .raw file here'));
bindText('encInfo', () => t('Headerless interleaved PCM'));
$('toEncoder').onclick = () => {
    selectEncoder(file, sourcePCM);
    location.hash = 'encoder';
};
$('encReuse').onclick = () => selectEncoder(file, sourcePCM);
$('encBrowse').onclick = () => $('encInput').click();
$('encInput').onchange = e => { selectEncoder(e.target.files[0]); e.target.value=''; };
for (const id of encFields) $(id).oninput = updateEncParams;
$('encCodec').onchange = clearEncoder;
updateEncParams();

// The native encoders consume signed interleaved PCM16.
async function pcm16(pcm, bits, signal) {
    if (bits === 16) return pcm;
    const stride = bits / 8;
    const chunks = [];
    for (let offset=0; offset<pcm.size; offset+=65536*stride) {
        const src = new Uint8Array(await pcm.slice(offset, offset+65536*stride).arrayBuffer());
        signal.throwIfAborted();
        const dst = new Int16Array(src.length/stride);
        for (let i=0, end=stride; i<dst.length; i++, end+=stride)
            dst[i] = bits===8 ? (src[i]-128)<<8 : src[end-2] | (src[end-1]<<8);
        chunks.push(dst);
    }
    return new Blob(chunks);
}

async function samePCM(a,b) {
    if (a.size !== b.size) return false;
    const step = 1024*1024;
    for (let i=0; i<a.size; i+=step) {
        const x = new Uint8Array(await a.slice(i,i+step).arrayBuffer());
        const y = new Uint8Array(await b.slice(i,i+step).arrayBuffer());
        if (!x.every((v,j) => v===y[j])) return false;
    }
    return true;
}

function encURL(blob) {
    const url = URL.createObjectURL(blob);
    encURLs.push(url);
    return url;
}

async function runEncTest(row, codec, rate, channels, pcm, signal) {
    const ext = codec==='opus' ? 'ogg' : codec==='flac' ? 'flac' : 'wav';
    const kb = bytes => (bytes / 1024).toFixed(1)+' KiB';
    const samples = pcm.size / (2 * channels);
    row.cells[2].textContent = kb(pcm.size);
    const {file, elapsed} = await audioJob({kind:'encode', pcm, codec, rate, channels, ext}, signal);
    row.cells[3].textContent = kb(file.size);
    row.cells[4].textContent = (file.size * 8 * rate / samples / 1000).toFixed(1)+' kbps';
    row.cells[5].textContent = elapsed.toFixed(1)+' ms';
    const download = document.createElement('a');
    download.href = encURL(file);
    download.download = file.name;
    download.innerHTML = icon('down') + ext.toUpperCase();
    row.cells[7].append(download);
    const decoded = await audioJob({file, format:ext, limit:0}, signal);
    if (decoded.info.rate !== rate || decoded.info.channels !== channels || !decoded.pcm.size)
        throw Error('Unsupported PCM format');
    // The stream demo emits whole blocks, including Opus lookahead in audio mode.
    const block = {adpcm:505, g722:2, opus:rate/50}[codec] || 1;
    const delay = codec==='opus' ? rate * 312 / 48000 : 0;
    const expected = Math.ceil((samples + delay) / block) * block;
    if (decoded.pcm.size !== expected*2*channels) throw Error('Unexpected PCM length');
    if (codec==='flac' && !await samePCM(pcm, decoded.pcm)) throw Error('PCM mismatch');
    signal.throwIfAborted();
    const play = document.createElement('button');
    const url = encURL(makeWav(decoded.pcm, rate, channels));
    play.innerHTML = icon('play');
    play.title = t('Listen');
    play.setAttribute('aria-label', t('Listen'));
    play.onclick = () => {
        $('encPlaying').textContent = file.name;
        $('encPreview').hidden = false;
        $('encPlayer').src = url;
        $('encPlayer').play();
    };
    row.cells[7].append(play);
}

function skipReason(codec, rate, channels) {
    if (codec==='g722' && (rate!==16000 || channels!==1)) return 'Requires 16 kHz mono';
    if (channels>2) return 'Mono or stereo only';
    if (rate>65535 || (codec==='opus' && ![8000,12000,16000,24000,48000].includes(rate)))
        return 'Unsupported rate';
    return '';
}
$('encRun').onclick = async () => {
    if (encTask) {
        clearEncoder();
        bindText('encState', () => t('Cancelled'));
        return;
    }
    if (!encSource || !encFields.every(id => $(id).reportValidity())) return;
    clearEncoder();
    const task = encTask = new AbortController();
    const {signal} = task;
    const rate = Number($('encRate').value);
    const channels = Number($('encChannels').value);
    const bits = Number($('encBits').value);
    const select = $('encCodec');
    const codecs = [...select.options].filter(o => o.value && (!select.value || o.selected));
    const input = encSource.pcm;
    let passed = 0, failed = 0, skipped = 0;
    bindText('encRun', () => t('Cancel'));
    bindText('encState', () => t('Processing audio…'));
    try {
        if (!input.size || input.size % (channels * bits/8)) throw Error('Incomplete PCM sample frame');
        const count = codecs.filter(o => !skipReason(o.value, rate, channels)).length;
        if (input.size * 16 / bits * count > 256 * 1024 ** 2)
            throw Error('Reduce the input duration or choose one codec.');
        const pcm = count ? await pcm16(input, bits, signal) : null;
        for (const {value:codec, text} of codecs) {
            signal.throwIfAborted();
            $('encHint').hidden = true;
            const row = $('encRows').insertRow();
            for (const value of [text,number(rate)+' Hz','—','—','—','—','—',''])
                row.insertCell().textContent = value;
            labelEncRow(row);
            const status = row.cells[6];
            const reason = skipReason(codec,rate,channels);
            if (reason) {
                status.className = 'skip';
                status.dataset.result = reason;
                status.textContent = t('Skipped')+' · '+t(reason);
                skipped++;
                continue;
            }
            const progress = (passed+failed+skipped+1)+'/'+codecs.length;
            bindText('encState', () => t('Encoding…')+' '+progress+' · '+text+' · '+rate+' Hz');
            try {
                await runEncTest(row, codec, rate, channels, pcm, signal);
                status.className = 'pass';
                status.dataset.result = codec==='flac'?'PCM identical':'Passed';
                status.textContent = t(status.dataset.result);
                passed++;
            } catch (err) {
                if (signal.aborted) return;
                status.className = 'fail';
                status.dataset.result = err.message;
                status.textContent = errorText(err.message);
                failed++;
            }
        }
        $('encState').className = failed ? 'fail' : '';
        bindText('encState', () => t('Passed')+' '+passed+' · '+t('Skipped')+' '+skipped+' · '+t('Failed')+' '+failed);
    } catch (err) {
        if (signal.aborted) return;
        $('encState').className = 'fail';
        bindText('encState', () => errorText(err.message));
    } finally {
        if (task === encTask) {
            encTask = null;
            bindText('encRun', () => t('Encode'));
        }
    }
};

let rsSource, rsResult, rsTask;
const rsFields = ['rsRate','rsChannels','rsBits'];
for (let q=0; q<=10; q++) $('rsQuality').add(new Option('Q'+q, q, false, q===4));

function resetConversion() {
    rsTask?.abort();
    rsTask = rsResult = null;
    $('rsPlayer').pause();
    $('rsPlayer').removeAttribute('src');
    $('rsPlayer').load();
    for (const id of ['rsPCM','rsWAV']) {
        if ($(id).href) URL.revokeObjectURL($(id).href);
        $(id).removeAttribute('href');
    }
    $('rsResult').hidden = true;
    $('rsState').className = '';
    bindText('rsState', () => t('Ready'));
    bindText('rsRun', () => t('Convert'));
    const rateChange = $('rsTarget').value && +$('rsTarget').value !== +$('rsRate').value;
    $('rsQuality').disabled = !rateChange;
    bindText('rsNote', () => t(rateChange ? 'SpeexDSP uses PCM16 internally for rate changes.' :
        'Leave output fields blank to keep the original values.'));
}
function selectResampler(input, decoded) {
    if (!input) return;
    if (!decoded && !/\.(pcm|raw)$/i.test(input.name)) {
        resetConversion();
        $('rsState').className = 'fail';
        bindText('rsState', () => t('Open compressed audio or WAV in Decoder first.'));
        return;
    }
    const pcm = decoded ? decoded.pcm : input;
    rsSource = {pcm, name:input.name, decoded:!!decoded};
    bindText('rsName', () => decoded ? input.name.replace(/\.[^.]*$/, '')+'.pcm' : input.name);
    bindText('rsInfo', () => (pcm.size / 1048576).toFixed(2)+' MiB · '+t(decoded ? 'Using decoded PCM' : 'Headerless interleaved PCM'));
    for (const id of rsFields) $(id).disabled = !!decoded;
    if (decoded) {
        $('rsRate').value = decoded.info.rate;
        $('rsChannels').value = decoded.info.channels;
        $('rsBits').value = decoded.info.bits;
    }
    $('rsRun').disabled = false;
    resetConversion();
}
bindText('rsName', () => t('Drop a .pcm or .raw file here'));
bindText('rsInfo', () => t('Headerless interleaved PCM'));
$('rsBrowse').onclick = () => $('rsInput').click();
$('rsInput').onchange = e => { selectResampler(e.target.files[0]); e.target.value=''; };
$('rsReuse').onclick = () => selectResampler(file, sourcePCM);
$('toResampler').onclick = () => {
    selectResampler(file, sourcePCM);
    location.hash = 'resampler';
};
$('rsEncode').onclick = () => {
    selectEncoder({name:$('rsPCM').download}, rsResult);
    location.hash = 'encoder';
};
const rsParams = document.querySelectorAll('.rsFields input, .rsFields select');
for (const field of rsParams) field.oninput = resetConversion;
resetConversion();

$('rsRun').onclick = async () => {
    if (rsTask) {
        resetConversion();
        bindText('rsState', () => t('Cancelled'));
        return;
    }
    if (!rsSource || ![...rsParams].every(field => field.reportValidity())) return;
    resetConversion();
    const rate = +$('rsRate').value, channels = +$('rsChannels').value, bits = +$('rsBits').value;
    const target = {rate:+$('rsTarget').value || rate, channels:+$('rsOutChannels').value || channels,
                    bits:+$('rsOutBits').value || bits};
    if (target.rate===rate && target.channels===channels && target.bits===bits) {
        bindText('rsState', () => t('Change at least one output setting.'));
        return;
    }
    const task = rsTask = new AbortController();
    bindText('rsRun', () => t('Cancel'));
    bindText('rsState', () => t('Processing audio…'));
    try {
        const {pcm, frames, count, elapsed} = await audioJob({kind:'resample', pcm:rsSource.pcm,
            rate, channels, bits, target, quality:+$('rsQuality').value}, task.signal);
        task.signal.throwIfAborted();
        rsResult = {pcm, info:target, converted:true};
        const stem = rsSource.name.replace(/\.[^.]*$/, '')+'_'+target.rate+'Hz_'+target.channels+'ch_'+target.bits+'bit';
        $('rsPCM').download = stem+'.pcm';
        $('rsWAV').download = stem+'.wav';
        $('rsPCM').href = URL.createObjectURL(pcm);
        $('rsWAV').href = URL.createObjectURL(makeWav(pcm,target.rate,target.channels,target.bits));
        $('rsPlayer').src = $('rsWAV').href;
        const format = (r,c,b) => number(r)+' Hz · '+c+t(' ch')+' · '+b+t(' bit');
        bindText('rsFormat', () => format(rate,channels,bits)+'  →  '+format(target.rate,target.channels,target.bits));
        bindText('rsStats', () => number(frames)+' → '+number(count)+t(' frames')+' · '+
            (count/target.rate).toFixed(3)+' s · '+number(pcm.size)+' B · '+t('Conversion time')+' '+elapsed.toFixed(2)+' ms');
        $('rsResult').hidden = false;
        bindText('rsState', () => t('Converted'));
    } catch (err) {
        if (task.signal.aborted) return;
        $('rsState').className = 'fail';
        bindText('rsState', () => errorText(err.message));
    } finally {
        if (task === rsTask) {
            rsTask = null;
            bindText('rsRun', () => t('Convert'));
        }
    }
};

const afePlayers = document.querySelectorAll('#afe audio');
for (const audio of afePlayers) audio.onplay = () => {
    for (const other of afePlayers) if (audio !== other) other.pause();
};
const afeSources = {};
let afeTask;

function resetAFE(error) {
    afeTask?.abort();
    afeTask = null;
    $('afeAudio').pause();
    $('afeAudio').removeAttribute('src');
    $('afeAudio').load();
    for (const id of ['afePCM','afeWAV']) {
        if ($(id).href) URL.revokeObjectURL($(id).href);
        $(id).removeAttribute('href');
    }
    $('afeResult').hidden = true;
    $('afeDelay').disabled = !$('aec').checked;
    $('afeState').className = error ? 'fail' : '';
    bindText('afeState', () => error ? errorText(error) : t('Ready'));
    bindText('afeRun', () => t('Run 3A'));
}

function previewAFE(side) {
    const audio = $(side+'Audio');
    if (!audio) {
        const track = afeSources[side];
        bindText(side+'Name', () => track ? track.name || t('Test signal') : '—');
        return;
    }
    audio.pause();
    if (audio.src) URL.revokeObjectURL(audio.src);
    const pcm = afeSources[side];
    if (pcm) audio.src = URL.createObjectURL(makeWav(pcm,+$('afeRate').value,1));
    else audio.removeAttribute('src');
    audio.load();
    bindText(side+'Name', () => pcm ? pcm.name || t(side==='near' ? 'Speech + echo + noise' : 'Reference speech') : '—');
}

const afeInputError = 'Choose raw PCM (10 ms minimum, 128 MiB maximum).';
function selectAFE(side, file) {
    if (file && (!/\.(pcm|raw)$/i.test(file.name) || !file.size || file.size%2 || file.size>128*1024**2))
        return resetAFE(afeInputError);
    resetAFE();
    // Never pair an imported recording with a synthetic reference.
    if (afeSources.near && !afeSources.near.name) {
        afeSources.near = afeSources.far = afeSources.clean = afeSources.echo = null;
        previewAFE('clean');
        previewAFE('echo');
        $('afeRate').disabled = false;
        previewAFE('near');
        previewAFE('far');
    }
    if (side === 'near' && afeSources.near) {
        afeSources.clean = afeSources.echo = null;
        previewAFE('clean');
        previewAFE('echo');
    }
    afeSources[side] = file;
    previewAFE(side);
}

function loadAFEDemo() {
    resetAFE();
    // Bundled one-second mono WAVs have a 44-byte header and 16000 samples.
    function samples(key) {
        const bytes = Uint8Array.from(atob(window.testSamples[key]), c => c.charCodeAt(0));
        return new Int16Array(bytes.buffer,44);
    }
    const yes = samples('yes'), no = samples('no'), noise = samples('noise');
    const near = new Int16Array(16000*6), far = new Int16Array(near.length);
    const clean = new Int16Array(near.length), echo = new Int16Array(near.length);
    for (let i=0; i<near.length; i++) {
        const j = i%16000;
        far[i] = i<80000 ? 2*no[j] : 0;
        const speech = i>=32000 && i%32000<16000 ? yes[j]*0.45 : 0;
        const reflected = (far[i-640] || 0)*0.55 + (far[i-1280] || 0)*0.2;
        clean[i] = speech;
        echo[i] = reflected;
        near[i] = speech + noise[j]*0.23 + reflected;
    }
    $('afeRate').value = '16000';
    $('afeRate').disabled = true;
    $('afeDelay').value = '0';
    afeSources.near = new Blob([near]);
    afeSources.far = new Blob([far]);
    afeSources.clean = new Blob([clean]);
    afeSources.echo = new Blob([echo]);
    previewAFE('clean');
    previewAFE('echo');
    previewAFE('near');
    previewAFE('far');
}

for (const side of ['near','far','clean','echo']) {
    const input = $(side+'File');
    $(side+'Open').onclick = () => input.click();
    input.onchange = () => {
        if (input.files.length) selectAFE(side, input.files[0]);
        input.value = '';
    };
}
$('afeDemo').onclick = loadAFEDemo;
for (const side of ['far','clean','echo']) {
    $(side+'Clear').onclick = () => {
        resetAFE();
        afeSources[side] = null;
        previewAFE(side);
    };
}
$('afeInputs').oninput = e => {
    resetAFE();
    if (e.target === $('afeRate')) {
        previewAFE('near');
        previewAFE('far');
    }
};
$('afeRun').onclick = async () => {
    if (afeTask) return resetAFE('Cancelled');
    resetAFE();
    const {near, far, clean, echo} = afeSources;
    const rate = +$('afeRate').value;
    const aec = $('aec').checked;
    if (!near || near.size < rate/50 || (far && far.size < rate/50)) return resetAFE(afeInputError);
    if ([clean,echo].some(track => track && track.size !== near.size))
        return resetAFE('Scoring tracks must match the microphone length.');
    if (aec && !far) return resetAFE('Echo cancellation needs a far-end reference.');
    if (aec && !$('afeDelay').reportValidity()) return;
    const task = afeTask = new AbortController();
    bindText('afeRun', () => t('Cancel'));
    bindText('afeState', () => t('Processing audio…'));
    try {
        const {pcm,frames,farFrames,voice,elapsed,score} = await audioJob({kind:'afe',near,far,clean,echo,rate,aec,
            ns:$('ns').checked, agc:$('agc').checked, delay:aec ? +$('afeDelay').value : 0}, task.signal);
        task.signal.throwIfAborted();
        $('afePCM').href = URL.createObjectURL(pcm);
        $('afeWAV').href = URL.createObjectURL(makeWav(pcm,rate,1));
        $('afeAudio').src = $('afeWAV').href;
        $('afeTime').textContent = elapsed.toFixed(2)+' ms';
        $('afeUsage').textContent = (elapsed / (frames * 10) * 100).toFixed(2)+'%';
        $('afeNear').textContent = score.near?.toFixed(5) ?? '—';
        $('afeEcho').textContent = score.echo?.toFixed(5) ?? '—';
        $('afeMissing').hidden = score.near != null && score.echo != null;
        bindText('afeStats', () => number(frames)+t(' frames')+' · '+(frames/100).toFixed(2)+' s · '+
            t('Frames with reference')+' '+number(farFrames)+' · '+t('Voice frames')+' '+number(voice)+
            (score.lag == null ? '' : ' · '+t('Aligned delay')+' '+(score.lag*1000/rate).toFixed(2)+' ms · '+
                t('Scored frames')+' '+number(score.frames)));
        $('afeResult').hidden = false;
        bindText('afeState', () => t('Processed'));
        bindText('afeRun', () => t('Run 3A'));
        afeTask = null;
    } catch (err) {
        if (!task.signal.aborted) resetAFE(err.message);
    }
};

applyLanguage();
showPage();
