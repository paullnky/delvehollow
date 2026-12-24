#!/usr/bin/env python3
"""Prüft die Zeichenketten des Spielcodes gegen die Grenzen des Microsoft-Compilers (Xbox-Fassung).

Der Compiler von Visual Studio nimmt eine Zeichenkette nur bis 16380 Bytes am Stück (Fehler C2026) und, aus mehreren Stücken
zusammengesetzt, bis 65535 Bytes (Fehler C1091). Die Compiler für Android und den Mac kennen diese Grenzen nicht: Ein zu lang
gewordener Shader fällt dort nicht auf und bricht erst den Xbox-Workflow ab (so von 2.19 bis 2.27 geschehen).

    python3 xbox/zeichenketten-pruefen.py            alle Quellen des Spiels (app/src/main/cpp, core/, xbox/src/)
    python3 xbox/zeichenketten-pruefen.py DATEI ...  nur diese Dateien

Ausgabe: jede Zeichenkette, die über der Grenze liegt (ZU LANG) oder ihr nahe kommt (knapp). Rückgabewert 1, wenn eine zu
lang ist. Abhilfe: die Zeichenkette an einem Zeilenanfang teilen, im Rohtext mit  )" R"(  (siehe WORLD_FS in renderer.cpp)."""
import sys,re,os,glob
def scan(path):
    s=open(path,encoding='utf-8',errors='replace').read()
    i=0;n=len(s);toks=[]   # (start_line, bytes, kind)
    line=1
    out=[]
    cur=None  # laufende Kette: [start_line, total, max_piece, pieces]
    def flush():
        nonlocal cur
        if cur: out.append(tuple(cur))
        cur=None
    while i<n:
        c=s[i]
        if c=='\n': line+=1;i+=1;continue
        if c in ' \t\r': i+=1;continue
        if s.startswith('//',i):
            j=s.find('\n',i); j=n if j<0 else j; i=j; continue
        if s.startswith('/*',i):
            j=s.find('*/',i+2); j=n-2 if j<0 else j
            line+=s.count('\n',i,j+2); i=j+2; continue
        m=re.match(r'(u8|u|U|L)?R"([^()\\ ]{0,16})\(',s[i:i+32])
        if m:
            d=m.group(2); st=i+m.end(); end=s.find(')'+d+'"',st)
            body=s[st:end]; b=len(body.encode('utf-8'))
            if cur is None: cur=[line,0,0,0]
            cur[1]+=b; cur[2]=max(cur[2],b); cur[3]+=1
            line+=body.count('\n'); i=end+len(d)+2; continue
        if c=='"':
            j=i+1; b=0
            while j<n and s[j]!='"':
                if s[j]=='\\': j+=2; b+=1
                else:
                    b+=len(s[j].encode('utf-8')); j+=1
            if cur is None: cur=[line,0,0,0]
            cur[1]+=b; cur[2]=max(cur[2],b); cur[3]+=1
            i=j+1; continue
        if c=="'":
            j=i+1
            while j<n and s[j]!="'":
                j+=2 if s[j]=='\\' else 1
            i=j+1; flush(); continue
        flush(); i+=1
    flush()
    return out
files=sys.argv[1:]
if not files:
    root=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')
    cpp=os.path.join(root,'app','src','main','cpp')
    files=sorted(glob.glob(os.path.join(cpp,'*.cpp')))+sorted(glob.glob(os.path.join(cpp,'*.h')))+sorted(glob.glob(os.path.join(cpp,'core','*.h')))+sorted(glob.glob(os.path.join(root,'xbox','src','*.*')))
bad=0
for p in files:
    for (ln,total,mx,k) in scan(p):
        if mx>16000 or total>60000 or mx>14000 or total>50000:
            flag='ZU LANG' if (mx>16380 or total>65535) else 'knapp'
            print(f'{p}:{ln}: Kette aus {k} Literalen, zusammen {total} Bytes, größtes {mx} Bytes  [{flag}]')
            bad+= flag=='ZU LANG'
print('Zeichenketten über der Grenze:',bad)
# Windows und macOS unterscheiden bei Dateinamen Groß- und Kleinschreibung nicht: Köpfe, die sich nur darin unterscheiden (auch in
# verschiedenen Suchordnern, z. B. world.h und core/World.h), werden dort verwechselt.
if len(sys.argv)<2:
    names={}
    for p in glob.glob(os.path.join(cpp,'*.h'))+glob.glob(os.path.join(cpp,'core','*.h')):
        names.setdefault(os.path.basename(p).lower(),[]).append(os.path.relpath(p,cpp))
    same=[v for v in names.values() if len(v)>1]
    for v in same: print('GLEICHER NAME unter Windows/macOS:',' und '.join(sorted(v)))
    print('Verwechselbare Dateinamen:',len(same))
    bad+=len(same)
sys.exit(1 if bad else 0)
