# Puts web/page_head.html, app.css and app.js into ../Rtos6_ui/OTA_html.h
import os
W=os.path.dirname(os.path.abspath(__file__)); p=os.path.join(W,'..','OTA_html.h')
if not os.path.exists(p): p=os.path.join(W,'..','Rtos6_ui','OTA_html.h')
s=open(p).read()
for name,f in (('html_header','page_head.html'),('app_css','app.css'),('app_js','app.js')):
    a=s.index('const char %s[] PROGMEM = R"=====(' % name); a=s.index('(',s.index('R"=====',a))+1
    b=s.index(')=====";',a); x=open(os.path.join(W,f)).read(); assert ')=====' not in x
    s=s[:a]+('\n' if name=='html_header' else '')+x+s[b:]
open(p,'w').write(s); print('OTA_html.h updated')
