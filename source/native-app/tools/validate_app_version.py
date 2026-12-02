"""Prevent an installer from carrying an older updater identity."""
import ast
from pathlib import Path
import re
import sys


def validate(root):
    tree = ast.parse((root / 'tools/build_info.py').read_text())
    info = next(node.value for node in tree.body if isinstance(node, ast.Assign)
                and any(isinstance(target, ast.Name) and target.id == 'info'
                        for target in node.targets))
    fields = {key.value: value for key, value in zip(info.keys, info.values)
              if isinstance(key, ast.Constant)}
    package = ast.literal_eval(fields['version'])
    revision = ast.literal_eval(fields['localTestBuild'])['revision']
    match = re.search(r'current_version\s*=\s*"([^"]+)"',
                      (root / 'update/core.hpp').read_text())
    if not match or package.split('-')[0] != match[1] or revision != match[1]:
        raise ValueError('Updater, package and build revision must have the same version')
    return match[1]


if __name__ == '__main__':
    print('App version identities match: ' + validate(
        Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[1]))
