"""Zieht die 3D-Ansicht aus der Weboberflaeche des Geraets (leskalight/seite.h) in ein Modul fuer Home Assistant.

So gibt es nur eine Fassung. Nach Aenderungen an seite.h ausfuehren: python3 tools/buehne.py
"""

from pathlib import Path

WURZEL = Path(__file__).parent.parent
ZIEL = WURZEL / "custom_components/leskalight/frontend/buehne.js"


def baue() -> str:
    """Inhalt des Moduls."""
    s = (WURZEL / "leskalight/seite.h").read_text(encoding="utf-8")

    def zeile(anfang: str) -> str:
        return next(z for z in s.splitlines() if z.startswith(anfang))

    teil = s[s.index("// ---------- Buehne ----------") : s.index("// ---------- Bausteine ----------")]
    return "\n".join(
        [
            "// Erzeugt von tools/buehne.py aus leskalight/seite.h. Nicht von Hand aendern.",
            "export function macheBuehne(wurzel){",
            "let rig=null,st=null,seite='show',wahl=new Set();const $=q=>wurzel.querySelector(q);",
            *(zeile(a) for a in ("function h(", "const LEER=", "const typ=", "const wled=", "const kanaele=", "const kann=", "const lage=")),
            teil.rstrip(),
            "return{element:buehne(),starte:()=>requestAnimationFrame(male),zeige:(r,s)=>{rig=r;st=s}}}",
            "",
        ]
    )


if __name__ == "__main__":
    ZIEL.parent.mkdir(exist_ok=True)
    ZIEL.write_text(baue(), encoding="utf-8")
