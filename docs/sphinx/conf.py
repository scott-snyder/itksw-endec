from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "src"))

project = "Endec"

extensions = [
    "sphinx.ext.autodoc",
    "sphinx.ext.autosummary",
    "sphinx.ext.napoleon",
    "sphinx_autodoc_typehints",
    "breathe",
    "myst_parser",
]

autosummary_generate = True
autodoc_typehints = "description"
autodoc_class_signature = "separated"
templates_path = ["_templates"]
exclude_patterns = ["_build"]

html_theme = "furo"

breathe_projects = {
    "endec": str(ROOT / "docs" / "xml"),
}
breathe_default_project = "endec"

PUBLIC_MODULE_ALIASES = {
    "itksw.pix.defs._defs": "itksw.pix.defs",
    "itksw.pix.ds._ds": "itksw.pix.ds",
    "itksw.pix.endec._endec": "itksw.pix.endec",
}


def replace_private_module_names(text):
    if text is None:
        return None
    for private, public in PUBLIC_MODULE_ALIASES.items():
        text = text.replace(private, public)
    return text


def skip_nanobind_internals(app, what, name, obj, skip, options):
    if name in {"@entries", "__new__"}:
        return True
    return skip


def rewrite_nanobind_docstring_modules(app, what, name, obj, options, lines):
    for i, line in enumerate(lines):
        lines[i] = replace_private_module_names(line)


def rewrite_nanobind_signature_modules(app, what, name, obj, options, signature, return_annotation):
    return replace_private_module_names(signature), replace_private_module_names(return_annotation)


def setup(app):
    app.connect("autodoc-skip-member", skip_nanobind_internals)
    app.connect("autodoc-process-docstring", rewrite_nanobind_docstring_modules)
    app.connect("autodoc-process-signature", rewrite_nanobind_signature_modules)
