"""Build a single offline HTML game including the C++ referee."""
from pathlib import Path
root = Path(__file__).resolve().parents[1]
web = root / "web"
html = (web / "index.html").read_text(encoding="utf8")
for name in ("style.css", "town.js", "art.js", "game.js"):
    src = root / "build" / name if name == "town.js" else web / name
    data = src.read_text(encoding="utf8")
    tag = "style" if name.endswith(".css") else "script"
    marker = f"<!-- {name} -->"
    assert html.count(marker) == 1
    html = html.replace(marker, f"<{tag}>" + data.replace("</script", r"<\/script") + f"</{tag}>")
(root / "build" / "OurTown.html").write_text(html, encoding="utf8")
