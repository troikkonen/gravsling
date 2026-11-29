# build index.html (artifact page) and the website files from the template
#   python3 tools/build.py src .   (from the repo root)
# SITE_DIR gets public/index.html (a full page) and netlify/shared/game.mjs (the physics and level checks the server uses)
import sys, os
B = sys.argv[1]; SITE = sys.argv[2] if len(sys.argv) > 2 else None
def block(src, a, b):
    s = open(os.path.join(B, src)).read(); return s[s.index(a):s.index(b) + len(b)]
lv = open(os.path.join(B, 'levels.inc')).read()
open(os.path.join(B, 'levels.js'), 'w').write(lv.rstrip('\n') + "\nif (typeof module !== 'undefined') module.exports = { LEVELS };\n")
core = block('core.inc', '/*CORE START*/', '/*CORE END*/')
custom = block('custom.inc', '/*CUSTOM START*/', '/*CUSTOM END*/')
t = open(os.path.join(B, 'page2.tpl.html')).read()
t = t.replace('/*CORE*/', core).replace('/*CUSTOM*/', custom)
t = t.replace('/*LEVELS*/', block('levels.inc', '/*LEVELS START*/', '/*LEVELS END*/'))
t = t.replace('/*DAILY*/', block('daily.inc', '/*DAILY START*/', '/*DAILY END*/'))
t = t.replace('/*SOUND*/', open(os.path.join(B, 'sound.inc')).read())
open(os.path.join(B, 'index.html'), 'w').write(t)
print('built', len(t))
if SITE:
    head = ('<!doctype html>\n<html lang="en">\n<head>\n<meta charset="utf-8">\n'
            '<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover, user-scalable=no">\n'
            '<meta name="theme-color" content="#04060d">\n'
            '<meta name="description" content="Gravsling: slingshot a probe around real planets. Build your own levels and share them with a short code.">\n')
    page = head + t.replace('<meta name="claude:viewport-fit-sides" content="cover">\n', '') + '\n</html>\n'
    os.makedirs(os.path.join(SITE, 'public'), exist_ok=True)
    open(os.path.join(SITE, 'public', 'index.html'), 'w').write(page)
    os.makedirs(os.path.join(SITE, 'netlify', 'shared'), exist_ok=True)
    names = ['WORLD', 'DT', 'MAX_FLIGHT', 'launchVel', 'stepProbe', 'touchesFuel', 'nudge', 'touchesPickup',
             'LOOKS', 'MAX_BODIES', 'NAME_MAX', 'cleanName', 'cleanBy', 'cleanSpec', 'buildLevel', 'cleanSol', 'runShot']
    mod = ('// Made by tools/build.py from the game\'s own code, so the server checks levels exactly the way the game plays them.\n'
           '// Do not edit by hand.\n' + core + '\n' + custom + '\nexport { ' + ', '.join(names) + ' };\n')
    open(os.path.join(SITE, 'netlify', 'shared', 'game.mjs'), 'w').write(mod)
    print('site', len(page), len(mod))
