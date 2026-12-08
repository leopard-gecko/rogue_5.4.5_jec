#!/usr/bin/env python3
"""Generate Homebrew Formulas from the EXACT tar.gz staged for a Release.

Run in the checked-out Rogue 5.4.5 JEC repository. The Formula templates
match the separately maintained homebrew-game Formula install settings.
"""
import argparse
import hashlib
from pathlib import Path
import re

REPO = "leopard-gecko/rogue_5.4.5_jec"
FORMULAS = ("rogue54.rb", "rogue54-wizard.rb")
TEMPLATE_DIR = Path(__file__).resolve().parent.parent / "homebrew" / "templates"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--tag", required=True, help="Exact release tag, e.g. v059")
    parser.add_argument("--source", required=True, type=Path,
                        help="tar.gz downloaded from the current Actions run")
    parser.add_argument("--output-dir", required=True, type=Path)
    args = parser.parse_args()

    if not re.fullmatch(r"v[0-9]+", args.tag, flags=re.ASCII):
        parser.error("release tag must be v followed by decimal digits")
    # Keep the supplied tag spelling EXACTLY; v059 and v59 are different URLs.
    release_number = f"{int(args.tag[1:]):03d}"
    expected_name = f"rogue-5.4.5jec.{release_number}-src.tar.gz"
    if args.source.name != expected_name:
        parser.error(f"source archive must be {expected_name}, got {args.source.name}")
    if not args.source.is_file() or args.source.stat().st_size == 0:
        parser.error("source archive is missing or empty")

    sha = hashlib.sha256()
    with args.source.open("rb") as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b""):
            sha.update(chunk)
    source_sha256 = sha.hexdigest()
    version = f"5.4.5jec.{release_number}"
    url = (f"https://github.com/{REPO}/releases/download/"
           f"{args.tag}/{expected_name}")

    values = {
        "@SOURCE_URL@": url,
        "@VERSION@": version,
        "@SHA256@": source_sha256,
    }
    args.output_dir.mkdir(parents=True, exist_ok=True)
    for filename in FORMULAS:
        template = (TEMPLATE_DIR / f"{filename}.in").read_text(encoding="utf-8")
        for placeholder, value in values.items():
            if template.count(placeholder) != 1:
                raise ValueError(f"{filename}: expected one {placeholder} placeholder")
            template = template.replace(placeholder, value)
        if re.search(r"@[A-Z_]+@", template):
            raise ValueError(f"{filename}: unresolved placeholder")
        (args.output_dir / filename).write_text(template, encoding="utf-8")
        print(f"Generated {args.output_dir / filename}")

    print(f"Source SHA-256: {source_sha256}")
    print(f"Formula source URL: {url}")
    print("Publish the draft Release before updating homebrew-game.")


if __name__ == "__main__":
    main()
