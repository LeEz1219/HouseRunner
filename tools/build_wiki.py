"""Build a searchable GitHub Pages edition of the project's Markdown."""
import os
from pathlib import Path
import posixpath
import shutil
import subprocess
import sys
from urllib.parse import urlsplit, urlunsplit, unquote, quote
import yaml
import wiki_export as wiki

os.chdir(wiki.ROOT)
stage = Path('.build-wiki')
content = stage / 'content'
if content.is_dir():
    shutil.rmtree(content)
content.mkdir(parents=True)
pages = {p: ('index' if p == 'README.md' else wiki.slug(p)) + '.md' for p in wiki.sources()}
groups = {k: [] for k in ['Guides', 'UE5 Rebuild', 'Source reference', 'Release', 'Studio tools', 'Simulation studies']}
labels = {'README.md': 'Home', 'docs/reference/README.md': 'Symbol index',
          'DEVELOPMENT.md': 'Engineering notes',
          'RELEASE.md': 'Release notes', 'CONTRIBUTING.md': 'Contributing', 'NOTICES.md': 'Credits and notices'}

def dest(source, target):
    url = urlsplit(target)
    if url.scheme or url.netloc or not url.path or url.path.startswith('/'):
        return target
    path = posixpath.normpath(posixpath.join(posixpath.dirname(source), unquote(url.path)))
    if path.startswith('../'):
        raise ValueError(path)
    file = Path(path)
    if file.is_dir() and path + '/README.md' in pages:
        path += '/README.md'
    if path in pages:
        result = pages[path]
    elif file.is_file() and file.suffix.lower() in wiki.IMAGES | {'.csv', '.html', '.wav', '.txt'}:
        resource = content / 'files' / file
        if not resource.exists():
            resource.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(file, resource)
        result = quote(resource.relative_to(content).as_posix())
    else:
        if not file.exists():
            raise ValueError(f'Missing {path} referenced in {source}')
        kind = 'tree' if file.is_dir() else 'blob'
        result = f'{wiki.REPO}/{kind}/main/{quote(path)}'
    return urlunsplit(('', '', result, url.query, url.fragment))

for source, page in pages.items():
    data = Path(source).read_text(encoding='utf-8')
    title = labels.get(source, data.splitlines()[0].lstrip('# ').strip())
    if source.startswith('UE5/'):
        group = 'UE5 Rebuild'
    elif source.startswith('docs/reference/'):
        group = 'Source reference'
    elif '/' not in source and page[:2] in wiki.GUIDES:
        group = 'Guides'
        title = page[:2] + ' · ' + wiki.GUIDES[page[:2]][0]
    elif source.startswith('tools/'):
        group = 'Studio tools'
    elif source.startswith('docs/') or source == 'DEVELOPMENT.md':
        group = 'Simulation studies'
        if source.startswith(('docs/lab/', 'docs/encounters/')):
            title = ('Release' if '/encounters/' in source else 'Baseline') + ' · ' + Path(source).stem.capitalize()
    else:
        group = 'Release'
    if source != 'README.md':
        groups[group].append({title: page})
    lines = []
    fence = ''
    for line in data.splitlines(keepends=True):
        marker = wiki.FENCE.match(line)
        if fence:
            if marker and marker[1].startswith(fence) and not line[marker.end():].strip():
                fence = ''
        elif marker:
            fence = marker[1]
        elif not line.startswith(('    ', '\t')):
            line = wiki.INLINE.sub(lambda match: dest(source, match['url']) if match['url'] else match[0], line)
        lines.append(line)
    (content / page).write_text(''.join(lines) + f'\n\n---\n\n[Read the Markdown on GitHub]({wiki.REPO}/blob/main/{source})\n', encoding='utf-8')

groups['Source reference'].sort(key=lambda row: next(iter(row)) != 'Symbol index')
config = {
    'site_name': 'HouseRunner   /   Wiki', 'site_url': 'https://leez1219.github.io/HouseRunner/',
    'repo_url': wiki.REPO, 'repo_name': 'LeEz1219/HouseRunner', 'edit_uri': '',
    'docs_dir': 'content', 'site_dir': 'site', 'nav': [{'Home': 'index.md'}, *[{k: v} for k, v in groups.items()]],
    'theme': {'name': 'material', 'language': 'en', 'font': False,
              'icon': {'logo': 'material/home-lightning-bolt-outline', 'repo': 'fontawesome/brands/github'},
              'features': ['navigation.sections', 'navigation.top', 'search.highlight', 'content.code.copy'],
              'palette': [{'scheme': 'slate', 'primary': 'black', 'accent': 'teal',
                           'toggle': {'icon': 'material/weather-sunny', 'name': 'Light theme'}},
                          {'scheme': 'default', 'primary': 'black', 'accent': 'teal',
                           'toggle': {'icon': 'material/weather-night', 'name': 'Dark theme'}}]},
    'plugins': ['search'], 'markdown_extensions': ['tables', 'sane_lists', 'pymdownx.superfences',
        'pymdownx.tilde', {'pymdownx.arithmatex': {'generic': True}}, {'toc': {'permalink': True}}],
    'extra_css': ['house.css'], 'extra_javascript': ['https://cdn.jsdelivr.net/npm/mathjax@3.2.2/es5/tex-mml-chtml.js']}
(content / 'house.css').write_text("""
.md-grid {max-width: 82rem}
.md-typeset {font-size:.84rem;line-height:1.65}
.md-typeset h1 {font-weight:700;letter-spacing:-.025em;color:var(--md-default-fg-color)}
.md-typeset h2 {font-weight:650}
.md-typeset table:not([class]) {font-size:.75rem}
.md-typeset table:not([class]) td,.md-typeset table:not([class]) th {padding:.58em .85em}
.md-typeset img {border-radius:.35rem}
[data-md-color-scheme=slate] {--md-hue:213;--md-typeset-a-color:#58dfd1;--md-accent-fg-color:#9af6ee}
[data-md-color-scheme=default] {--md-typeset-a-color:#006d67}
.arithmatex {overflow-x:auto}
""", encoding='utf-8')
cfg = stage / 'mkdocs.yml'
cfg.write_text(yaml.safe_dump(config, sort_keys=False, allow_unicode=True), encoding='utf-8')
subprocess.run([sys.executable, '-m', 'mkdocs', 'build', '--strict', '-f', str(cfg)], check=True)
