"""Bundle the static site for offline use over file://."""
import base64
import json
import sys
from pathlib import Path

root = Path(sys.argv[1])


def read(name):
    return (root / name).read_text(encoding="utf-8")


samples = {}
for name in ("yes", "no", "noise", "silence"):
    path = Path(__file__).parent.parent / "files" / "testdata" / (name + "_1000ms.wav")
    samples[name] = base64.b64encode(path.read_bytes()).decode()
sample_script = "window.testSamples = " + json.dumps(samples) + ";\n"
(root / "samples.js").write_text(sample_script, encoding="utf-8")

wasm = base64.b64encode((root / "cherryavp_web.wasm").read_bytes()).decode()
worker = (
    read("cherryavp_web.js")
    + "\nself.moduleOptions = {wasmBinary: Uint8Array.from(atob('"
    + wasm
    + "'), c => c.charCodeAt(0))};\n"
    + read("worker.js")
)
script = (
    "window.workerURL = URL.createObjectURL(new Blob(["
    + json.dumps(worker)
    + "], {type:'text/javascript'}));\n"
    + sample_script
    + read("app.js")
)
html = read("index.html").replace('<link rel="stylesheet" href="style.css">', '<style>' + read("style.css") + '</style>')
logo = base64.b64encode((root / "logo.jpg").read_bytes()).decode()
html = html.replace('"logo.jpg"', f'"data:image/jpeg;base64,{logo}"')
html = html.replace('<script defer src="samples.js"></script>', '')
html = html.replace('<script defer src="app.js"></script>', '')
html = html.replace('</body>', '<script>\n' + script.replace('</script', '<\\/script') + '\n</script></body>')
(root / 'CherryAVP.html').write_text(html, encoding='utf-8')
