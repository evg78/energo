# Тестовый сервер: ответы в том же формате, что у настоящих сайтов (снят 24.12.2026 через браузер)
import http.server,urllib.parse as U,json,math,datetime as D,email.utils,random,sys,time
TZ=D.timezone(D.timedelta(hours=5));now=D.datetime.now(TZ);random.seed(5)
def rfc(m,f='+0500'):
    t=now-D.timedelta(minutes=m)
    return t.strftime('%a, %d %b %Y %H:%M:%S +0500') if f!='GMT' else (t.astimezone(D.timezone.utc)).strftime('%a, %d %b %Y %H:%M:%S GMT')
def rss(items,ns=''):return '<?xml version="1.0" encoding="UTF-8"?><rss version="2.0" %s><channel><title>T</title><link>http://x</link>'%ns+''.join('<item>'+i+'</item>' for i in items)+'</channel></rss>'
gz=[("Узбекистан за 22 дня декабря импортировал больше бензина, чем за предыдущие четыре месяца","Узбекистан с&nbsp;начала декабря импортировал 40 тысяч тонн бензина (52 млн литров)&nbsp;&mdash; в&nbsp;4,5 раза больше, чем за&nbsp;весь ноябрь.","benzin-import",70),("Комитет по конкуренции обсудил с агрегаторами такси меры по стабилизации цен","Комитет по&nbsp;конкуренции обсудил меры по&nbsp;стабилизации цен на&nbsp;такси.","taxi",110),("НГМК начал строительство нового завода по извлечению золота из руд Мурунтау за $729,7 млн","Навоийский горно-металлургический комбинат начал строительство гидрометаллургического завода №8.","ngmk-gmz-8",330),("«Нужно просто идти и встречаться». Временный поверенный в делах Украины — о сотрудничестве Ташкента и Киева","Что дали встречи глав МИД?","ukraine-2026",200)]
gazeta=rss(["<title>%s</title><description><![CDATA[%s]]></description><link>https://www.gazeta.uz/ru/2026/12/24/%s/</link><pubDate>%s</pubDate><guid>https://www.gazeta.uz/ru/2026/12/24/%s/</guid>"%(t,d,l,rfc(m,'GMT'),l) for t,d,l,m in gz])
kun=rss(["<guid>https://kun.uz/ru/news/%s</guid><title>%s</title><link>https://kun.uz/ru/news/%s</link><description><![CDATA[%s]]></description><pubDate>%s</pubDate><category>%s</category>"%(l,t,l,d,rfc(m),c) for t,d,l,m,c in [("В Навои поддельные кадастровые документы нанесли предприятию ущерб почти на 1 миллиард сумов","В городе Навои установлено, что должностные лица оформили земельный участок на основании поддельных документов.","navoi-1",430,"Общество"),("Полный календарь праздничных и выходных дней на 2027 год","В 2027 году в Узбекистане девять праздничных нерабочих дней.","cal",270,"Полезное"),("Узбекистан начнет отбор на ЧМ-2030 со второго этапа","Азиатская футбольная конфедерация объявила формат.","chm",470,"Спорт"),("Возле библиотеки Навои в Ташкенте откроют сквер","Не про город Навои.","bibl",500,"Общество")]])
ft="&lt;p&gt; &lt;b&gt;Узбекистан, Ташкент – АН Podrobno.uz.&lt;/b&gt; Узбекистан и Казахстан запустили совместный мониторинг качества воздуха. Теперь страны будут еженедельно &lt;a target=&quot;_blank&quot; href=&quot;https://drive.google.com/x&quot;&gt;публиковать&lt;/a&gt; данные о загрязнении.&amp;nbsp; &lt;/p&gt;"+''.join("&lt;p&gt; Абзац номер %d. Договоренность достигнута на встрече представителей двух стран, стороны решили готовить единый еженедельный бюллетень с результатами наблюдений за качеством воздуха и данными о погодных условиях, влияющих на распространение загрязняющих веществ.&amp;nbsp; &lt;/p&gt;"%i for i in range(1,12))+"&lt;p&gt;&lt;a href=&quot;https://t.me/podrobno&quot;&gt;&lt;b&gt;Самые быстрые новости в Телеграм. Присоединяйтесь.&lt;/b&gt;&lt;/a&gt;&lt;/p&gt;"
podr=rss(["<title>%s</title><link>https://podrobno.uz/cat/%s/</link><description></description><category>%s</category><yandex:full-text>%s</yandex:full-text><pubDate>%s</pubDate>"%(t,l,c,ft,rfc(m)) for t,l,c,m in [("Первый отчет о качестве воздуха на границе Узбекистана и Казахстана выявил превышение норм","air","Общество",95),("В Казахстане завершили расследование гибели 14 военных на Каспии. Семьи требуют открытого суда","kz","Мир",300)]],'xmlns:yandex="http://news.yandex.ru"')
nuz=rss(["<title>Главы МИД Узбекистана и Ирана провели переговоры в Ташкенте</title><link>https://nuz.uz/2026/12/24/glavy-mid/</link><pubDate>%s</pubDate><category><![CDATA[Политика]]></category><category><![CDATA[События]]></category><description><![CDATA[<p>В Ташкенте прошли переговоры глав внешнеполитических ведомств [&#8230;]</p><p>Сообщение <a href=\"x\">Главы МИД</a> появились сначала на <a href=\"y\">nuz.uz</a>.</p>]]></description>"%rfc(200)])
bing=rss(["<title>%s</title><link>http://www.bing.com/news/apiclick.aspx?ref=FexRss&amp;aid=&amp;tid=6b2d&amp;url=%s&amp;c=1&amp;mkt=en-us</link><description>%s</description><pubDate>%s</pubDate><News:Source>%s</News:Source>"%(t,U.quote(l,safe=''),d,rfc(m,'GMT'),s) for t,l,d,m,s in [("В Навои мужчины незаконно добывали золотосодержащую руду","https://repost.uz/zoloto","Двое жителей Хатырчинского района без разрешения добыли более тонны горной породы",2200,"repost"),("В аэропорту Навои хотят создать свободную экономическую зону","https://uzdaily.uz/ru/post/1","Проект обсуждается.",3300,"UzDaily.uz"),("Пыльца в Навои","https://gismeteo.ru/x","Прогноз",9000,"GISMETEO"),("В библиотеке Новосибирска нашли 200-летнюю рукопись стихов Алишера Навои","https://rg.ru/x","Рукопись",4000,"Российская газета"),("Навоийская область «импортирует» рабочую силу из других регионов — хоким","https://gazeta.uz/ru/2026/08/26/x/","Хоким рассказал",172000,"gazeta.uz")]])
def day(n):return (now-D.timedelta(days=n)).strftime('%Y/%m/%d')
nuzs='<html><head><script>var a="<a href=\'x\'>";</script></head><body>'+''.join('<div class="item"><a href="https://nuz.uz/%s/%s/" rel="bookmark" class="td-image-wrap" title="x"><span class="thumb"></span></a><h3 class="entry-title"><a href="https://nuz.uz/%s/%s/" rel="bookmark" title="z">%s</a></h3><time>x</time></div>'%(day(n),l,day(n),l,t) for t,l,n in [("В Навои готовится к запуску новая грузовая авиакомпания Ascent Airways","a1",3),("Энергия +650 МВт : на Навоийской ТЭС впервые разожгли новую газовую турбину","a2",12),("Зеленую зону за библиотекой Навои в Ташкенте отдадут под платную парковку","a3",94)])+'</body></html>'
daryo='<html><body><a href="/ru/">Daryo</a>'+''.join('<a class="c" href="/ru/%s/%s/"><span>0%d</span><img alt="%s"/><div><h3 class="t">%s</h3><time>7 декабря, 09:21</time><span>2 мин</span></div></a>'%(day(n),l,i+1,t,t) for i,(t,l,n) in enumerate([("Пакистанская компания примет участие в реализации проекта «Новый Навои»","d1",17),("В хокимияте прокомментировали фото «благоустроенной» с помощью ИИ махалли в Навои","d2",136)]))+'</body></html>'
def many(cats,src,n=30,desc=True):
    T=["Тестовый заголовок о событиях в стране и о том, что происходит сейчас","Ученые рассказали о новом способе хранения энергии","Матч чемпионата завершился со счетом 3:1","Центробанк объявил решение по ключевой ставке на следующий квартал","В музее открылась выставка современного искусства"]
    return rss(["<title>%s: %s, выпуск %d</title><link>https://%s/%d</link><guid>https://%s/%d</guid><description>%s</description><category>%s</category><pubDate>%s</pubDate>"%(src,T[i%5],i,src,i,src,i,"<![CDATA[Краткое описание новости номер %d с подробностями.]]>"%i if desc else "<![CDATA[]]>",cats[i%len(cats)],rfc(12+i*23)) for i in range(n)])
rbc=rss(["<title>Рынок металлов: золото подешевело</title><link>https://rbc.ru/1</link><description>Коротко</description><category>Экономика</category><rbc_news:full-text>Первый абзац полного текста РБК.&lt;br&gt;Второй абзац полного текста, он длиннее первого и содержит подробности о ценах на металлы.</rbc_news:full-text><pubDate>%s</pubDate>"%rfc(33)],'xmlns:rbc_news="x"')
base=now.replace(hour=0,minute=0,second=0,microsecond=0)
def wx():
    n=240;t=[base+D.timedelta(hours=i) for i in range(n)];temp=[-3+0.35*(i//24)+4.2*math.sin((x.hour-9)/24*2*math.pi)+random.random() for i,x in enumerate(t)]
    code=[3 if i<30 else 45 if i<36 else 2 if i<60 else 71 if i<80 else 61 if i<100 else 0 if i<150 else 95 if i<156 else 1 for i in range(n)]
    pr=[0 if c in(0,1,2,3,45) else round(random.random()*1.6,2) for c in code]
    h=dict(time=[x.strftime('%Y-%m-%dT%H:%M') for x in t],temperature_2m=[round(x,1) for x in temp],apparent_temperature=[round(x-4,1) for x in temp],relative_humidity_2m=[int(70+20*math.cos(i/4)) for i in range(n)],precipitation_probability=[0 if not p else int(30+p*40) for p in pr],precipitation=pr,weather_code=code,surface_pressure=[988.9+i/40 for i in range(n)],wind_speed_10m=[round(2+3*random.random(),2) for i in range(n)],wind_gusts_10m=[round(5+6*random.random(),1) for i in range(n)],wind_direction_10m=[(i*7)%360 for i in range(n)],visibility=[None if i%50==9 else 10980.0 for i in range(n)],is_day=[1 if 8<=x.hour<17 else 0 for x in t])
    d=[base+D.timedelta(days=i) for i in range(10)];S=lambda k,f:[round(f(h[k][i*24:i*24+24]),2) for i in range(10)]
    dd=dict(time=[x.strftime('%Y-%m-%d') for x in d],weather_code=[max(code[i*24:i*24+24]) for i in range(10)],temperature_2m_max=S('temperature_2m',max),temperature_2m_min=S('temperature_2m',min),apparent_temperature_max=S('apparent_temperature',max),apparent_temperature_min=S('apparent_temperature',min),sunrise=[x.strftime('%Y-%m-%dT07:58') for x in d],sunset=[x.strftime('%Y-%m-%dT17:17') for x in d],uv_index_max=[2.55]*10,precipitation_sum=S('precipitation',sum),snowfall_sum=[0]*10,precipitation_probability_max=S('precipitation_probability',max),wind_speed_10m_max=S('wind_speed_10m',max),wind_gusts_10m_max=S('wind_gusts_10m',max),wind_direction_10m_dominant=[161,200,10,45,90,135,180,225,270,315])
    c=dict(time=now.strftime('%Y-%m-%dT%H:00'),interval=900,temperature_2m=-3.7,relative_humidity_2m=92,apparent_temperature=-7.9,is_day=0,precipitation=0.0,weather_code=3,cloud_cover=95,surface_pressure=988.9,wind_speed_10m=2.83,wind_direction_10m=228,wind_gusts_10m=5.2,visibility=10980.0)
    return json.dumps(dict(latitude=40.1,current=c,hourly=h,daily=dd))
air=json.dumps({"current":{"time":"x","european_aqi":31,"us_aqi":54,"pm10":11.0,"pm2_5":10.4,"dust":0.0,"nitrogen_dioxide":4.7,"sulphur_dioxide":3.3,"ozone":40.0,"carbon_monoxide":187.0,"ammonia":None},"hourly":{"time":[]}})
def models():
    d=[(base+D.timedelta(days=i)).strftime('%Y-%m-%d') for i in range(7)];o={"time":d}
    for m,a,b in(("ecmwf_ifs025",.4,-6.2),("icon_global",-.3,-7.2),("gfs_global",3.2,-3.8),("gem_global",.6,-10.6)):
        o["temperature_2m_max_"+m]=[round(a+i*random.uniform(-1,1),1) for i in range(7)];o["temperature_2m_min_"+m]=[round(b+i*random.uniform(-1,1),1) for i in range(7)];o["precipitation_sum_"+m]=[0.0 if i<4 else round(random.random()*3,1) for i in range(7)]
    o["temperature_2m_max_gem_global"][6]=None
    return json.dumps({"daily":o})
wk="== 27—30 мая ==\n\n[[Файл:3rd.jpg|right|120px|Портрет [[Добсон, Уильям|Уильяма Добсона]]]]\n* '''[[Комптон, Джеймс, 3-й граф Нортгемптон|Граф-роялист]]''' {{наилл}} после поражения в [[Английская революция|гражданской войне]] ушёл в переводчики.\n* '''[[Частная жизнь кота|Первый фильм]]''' «с [[Точка зрения|точки зрения]] кошки» был снят в 1944 году.\n* Во времена [[Империя Сун|династии Сун]] '''[[Китайский костяной шар|дьявольские шары]]''' {{наилл}} производились на [[Токарный станок|токарных станках]].\n* '''[[Самсоновский канал|Водный путь]]''' к [[Большой дворец (Петергоф)|Петергофскому дворцу]] несколько лет был противотанковым рвом.\n* Для борьбы с [[Лихорадка денге|лихорадкой, которую разносят комары]], '''[[Утарини, Ади|используют]]''' комаров же.\n* '''[[Икскуль|Общественную деятельницу]]''' ''(на илл.)'' [[Чехов, Антон Павлович|знаменитый русский писатель]] непочтительно называл «баронессой Выхухоль».\n{{-}}"
dayx="24 декабря — 358-й день года.\n\n\n== Праздники и памятные дни ==\n\n\n=== Национальные ===\n Россия — День воинской славы\n\n\n== События ==\n\n\n=== До XIX века ===\n971 — Джаухар, основатель Каира, отражает нападение карматов.\n1790 — русские войска под командованием Суворова взяли крепость Измаил.\n\n\n=== XIX век ===\n"+''.join("%d — событие, о котором рассказывает статья, с достаточно длинным описанием для проверки переноса строк.\n"%y for y in range(1801,1830))+"\n\n== Родились ==\n\n1166 — Иоанн Безземельный.\n"
art='<html><head><title>t</title><style>p{a:b}</style></head><body><nav><p>Меню меню меню меню меню меню меню меню меню меню меню</p></nav><form id="aspnetForm"><div class="wrap"><h1>Заголовок</h1><div class="text"><p>Первый абзац статьи: он достаточно длинный, чтобы программа приняла его за основной текст страницы.</p><script>if(a<b){document.write("<p>мусор</p>")}</script><p>Второй абзац со <a href="x">ссылкой</a> и&nbsp;неразрывным пробелом &laquo;в кавычках&raquo;, тоже длинный и содержательный.</p><h2>Подзаголовок внутри</h2><p>Третий абзац завершает статью. В нём говорится о том, что будет дальше и чего ждать жителям города.</p><ul><li>Пункт первый</li></ul></div><div class="side"><p>Реклама короткая</p><p>Читайте также: другая новость, довольно длинная строка про совсем другое событие</p></div></div></form><footer><p>Подвал сайта, контакты редакции, телефоны и прочее, что не относится к статье совсем</p></footer></body></html>'
def met():
    b=now.astimezone(D.timezone.utc).replace(minute=0,second=0,microsecond=0);ts=[];t=b
    for i in range(90):
        hourly=i<58
        h=(t+D.timedelta(hours=5)).hour;T=-2+4.5*math.sin((h-9)/24*2*math.pi)
        d={"instant":{"details":{"air_pressure_at_sea_level":1039.1,"air_temperature":round(T,1),"cloud_area_fraction":81.2,"relative_humidity":91.4,"wind_from_direction":227.5,"wind_speed":2.8,"ultraviolet_index_clear_sky":max(0,round(1.9*math.sin((h-6)/12*math.pi),1)) if 6<h<18 else 0.0}}}
        sym="cloudy" if i<20 else "lightsnow" if i<30 else "partlycloudy_night" if h<8 or h>17 else "partlycloudy_day"
        if hourly:d["next_1_hours"]={"summary":{"symbol_code":sym},"details":{"precipitation_amount":0.4 if sym=="lightsnow" else 0.0}}
        if i<88:d["next_6_hours"]={"summary":{"symbol_code":sym},"details":{"precipitation_amount":1.2 if sym=="lightsnow" else 0.0}}
        ts.append({"time":t.strftime('%Y-%m-%dT%H:%M:%SZ'),"data":d});t+=D.timedelta(hours=1 if hourly else 6)
    return json.dumps({"type":"Feature","properties":{"meta":{},"timeseries":ts}})
import os
MODE=os.environ.get('MODE','')
def answer(u):
    if 'api.met.no' in u:return met()
    if 'air-quality' in u:return air
    if 'models=' in u:return models()
    if 'open-meteo' in u:return wx()
    if 'bing.com/news/search' in u:return bing
    if 'nuz.uz/?s' in u:return nuzs
    if 'daryo.uz/ru/regions' in u:return daryo
    if 'gazeta.uz/ru/rss' in u:return gazeta
    if 'kun.uz/news/rss' in u:return kun
    if 'podrobno.uz/rss' in u:return podr
    if 'nuz.uz/feed' in u:return nuz
    if 'tass.ru/rss' in u:return many(["Общество","В мире","Экономика и бизнес","Наука","Спорт"],"tass.ru")
    if 'interfax.ru/rss' in u:return many(["В России","В мире","Экономика"],"interfax.ru",25)
    if 'rbc.ru' in u and 'full.rss' in u:return rbc
    if 'lenta.ru/rss/news/world' in u:return many(["Мир"],"lenta.ru/w",60,False)
    if 'lenta.ru/rss' in u:return many(["Россия","Наука и техника","Силовые структуры","Культура"],"lenta.ru",80,False)
    if 'euronews' in u:return many(["Мир"],"euronews",20)
    if 'nplus1' in u:return many(["Физика","Космонавтика"],"nplus1.ru",10)
    if 'wikipedia' in u:
        if 'parse' in u:return json.dumps({"parse":{"title":"x","wikitext":wk}},ensure_ascii=False)
        if 'generator=random' in u:return json.dumps({"query":{"pages":[{"title":"Межевой (Ростовская область)","extract":"Межево́й — посёлок."},{"title":"Форест-Каунти","extract":"Форест-Каунти (англ. Forest County) — индейская резервация народа потаватоми, расположенная в северо-восточной части штата Висконсин, США.\nВторой абзац < с угловой скобкой."}]}},ensure_ascii=False)
        if 'wiki'in u and 'exsectionformat' in u:return json.dumps({"query":{"pages":[{"title":"24 декабря","extract":dayx}]}},ensure_ascii=False)
        return json.dumps({"query":{"pages":[{"title":"Китайский костяной шар","extract":"Китайский костяной шар — несколько резных шаров, вложенных один в другой.\nИх вытачивали на токарном станке."}]}},ensure_ascii=False)
    return art
class S(http.server.BaseHTTPRequestHandler):
    def do_GET(s):
        u=U.unquote(s.path[1:]);code=200
        if 'uza.uz' in u:code=403
        if 'open-meteo.com' in u:
            time.sleep(.4)
            if 'limit' in MODE:code=429
        if 'slow' in MODE:
            if any(x in u for x in('tass','lenta.ru/rss/news','daryo','bing')):time.sleep(90)
            else:time.sleep(1.2)
        b=answer(u).encode() if code!=429 else b'{"reason":"Daily API request limit exceeded","error":true}';s.send_response(code);s.send_header('Content-Length',str(len(b)));s.end_headers();s.wfile.write(b)
    def log_message(s,*a):pass
http.server.ThreadingHTTPServer(('0.0.0.0',8099),S).serve_forever()
