from pathlib import Path
from html import escape
out=[]
def save(name,h,w=800):
    Path(__file__).with_name('figures').joinpath(name+'.svg').write_text(f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}"><defs><marker id="a" markerWidth="12" markerHeight="10" refX="10" refY="5" orient="auto-start-reverse" markerUnits="userSpaceOnUse"><path d="M0 1L11 5L0 9Z"/></marker><marker id="ag" markerWidth="12" markerHeight="10" refX="10" refY="5" orient="auto-start-reverse" markerUnits="userSpaceOnUse"><path d="M0 1L11 5L0 9Z" fill="#666"/></marker></defs>'+''.join(out)+'</svg>',encoding='utf8')
    out.clear()
def t(x,y,s,z=23):
    lines=s.split('|')
    for i,l in enumerate(lines):
        out.append(f'<text font-family="Arial" font-size="{z}" text-anchor="middle" x="{x}" y="{y+z*.33+(i-(len(lines)-1)/2)*(z+4)}">{escape(l)}</text>')
def line(points,arr=0):
    a=' marker-end="url(#a)"' if arr else ''
    if arr==2:a+=' marker-start="url(#a)"'
    out.append(f'<polyline points="{points}" stroke="black" stroke-width="2" fill="none"{a}/>')
def box(x,y,w,h,s='',r=0,z=23):
    out.append(f'<rect x="{x-w/2}" y="{y-h/2}" width="{w}" height="{h}" rx="{r}" fill="white" stroke="black" stroke-width="2"/>')
    if s:t(x,y,s,z)
def diamond(x,y,w,h,s):
    line(f'{x-w/2},{y} {x},{y-h/2} {x+w/2},{y} {x},{y+h/2} {x-w/2},{y}')
    t(x,y,s,22)
def dot(x,y):
    out.append(f'<circle cx="{x}" cy="{y}" r="4"/>')
for y,lab,desc in [(67,'SPI','SCK, MOSI'),(218,'8 бит','D0…D7')]:
    box(145,y,270,94,'Микроконтроллер')
    box(655,y,270,94,'Модуль TFT')
    line(f'280,{y-17} 520,{y-17}',1)
    t(400,y-36,desc)
    line(f'280,{y+14} 520,{y+14}',1)
    t(400,y+34,'Управление')
    t(145,y+68,lab,21)
save('interfaces',306)
box(140,46,260,70,'Компьютер')
box(660,46,260,70,'Адаптер ST-LINK')
line('270,46 530,46',2);t(400,26,'USB')
box(660,210,260,90,'Плата Blue Pill|STM32F103C8T6')
line('660,81 660,165',2);t(575,123,'SWD и 3,3 В',21)
box(660,380,260,86,'Модуль TFT|ST7789, 240 × 320')
line('660,255 660,337',1);t(545,295,'SPI, упр., 3,3 В',21)
out.append('<rect x="10" y="165" width="260" height="90" fill="#f2f2f2" stroke="#666" stroke-width="2" stroke-dasharray="7 5"/>')
out.append('<text font-family="Arial" font-size="20" text-anchor="middle" fill="#555" x="140" y="204">Питание micro-USB</text>')
out.append('<text font-family="Arial" font-size="20" text-anchor="middle" fill="#555" x="140" y="229">5 В (альтернатива)</text>')
out.append('<polyline points="270,210 530,210" stroke="#666" stroke-width="2" stroke-dasharray="7 5" fill="none" marker-end="url(#ag)"/>')
out.append('<text font-family="Arial" font-size="20" text-anchor="middle" fill="#555" x="400" y="194">5 В → LDO 3,3 В</text>')
save('structure',435)

# Module terminals are identified by their silkscreen names.
swd = [('SWCLK','Такт SWD','PA14'),('SWDIO','Данные SWD','PA13'),
       ('GND','Общий','GND'),('3V3','+3,3 В¹','3V3')]
panel = [('PA5','SCK','SCL'),('PA7','MOSI','SDA'),('PB1','Сброс','RES'),
         ('PB0','Команда / данные','DC'),('PA4','Выбор','CS'),
         ('3V3','+3,3 В','VDD'),('GND','Общий','GND')]
def terminals(x,y,width,n,name,step):
    box(x,y+(n-1)*step/2,width,n*step)
    t(x,y-step/2-22,name,24)
    for i in range(1,n):
        h=y+(i-.5)*step
        line(f'{x-width/2},{h} {x+width/2},{h}')
def connect(x1,x2,y,step,rows):
    for i,(a,net,b) in enumerate(rows):
        h=y+i*step
        t(x1-64,h,a);t(x2+64,h,b)
        line(f'{x1},{h} {x2},{h}')
        t((x1+x2)/2,h-15,net,20)
def bl(x,y,step):
    line(f'{x-24},{y} {x-24},{y+2*step} {x},{y+2*step}')
    dot(x-24,y);t(x+64,y+2*step,'BL')
def boot(x,y):
    t(x+64,y,'BOOT0')
    line(f'{x},{y} {x-48},{y} {x-48},{y+21}')
    for i in range(3):
        line(f'{x-65+5*i},{y+21+6*i} {x-31-5*i},{y+21+6*i}')
terminals(106,74,128,4,'A1   ST-LINK',50)
terminals(592,74,128,5,'A2   Blue Pill',50)
connect(170,528,74,50,swd)
boot(528,274)
t(302,274,'Загрузка из Flash',21)
save('swd_fragment',316,710)
terminals(106,74,128,7,'A2   Blue Pill',48)
terminals(592,74,128,8,'A3   TFT',48)
connect(170,528,74,48,panel)
bl(528,314,48)
save('panel_fragment',440,710)

terminals(86,82,128,4,'A1   ST-LINK',62)
terminals(518,82,256,7,'A2   Blue Pill',62)
line('518,51 518,485')
terminals(950,82,128,8,'A3   TFT',62)
connect(150,390,82,62,swd)
connect(646,886,82,62,panel)
bl(886,392,62)
boot(390,454)
t(200,454,'Загрузка из Flash',22)
box(120,345,204,54,'Разъём|micro-USB',0,21)
line('222,345 278,345 278,330 390,330');t(325,313,'+5 В',21)
t(454,330,'5 В')
t(454,395,'Стаб. 3,3 В',19)
save('complete',560,1040)

# Startup and compile-time selection
box(400,31,200,50,'main',25)
line('400,56 400,84',1)
box(400,117,460,66,'init_display: плата и дисплей,|в Demo — красная заливка')
line('400,150 400,176',1)
diamond(400,226,280,100,'Запуск|успешен?')
line('540,226 594,226',1);t(567,207,'Нет',21)
box(694,226,200,72,'Сбой: E1h–E3h|Ожидание',16,22)
line('400,276 400,312',1);t(430,292,'Да')
line('204,358 204,312 596,312 596,358',1)
line('204,312 204,358',1)
t(400,334,'Выбор при сборке',20)
box(204,390,338,64,'Demo: тест цветов|Demo_ShowColors')
box(596,390,338,64,'Monitor: цикл приёма|PcMonitor_Run')
line('204,422 204,446',1)
diamond(204,496,260,100,'Тест|успешен?')
line('204,546 204,581',1);t(232,561,'Да')
box(204,614,308,66,'Чередовать страницы|Demo_ShowPage')
line('204,647 204,677',1)
diamond(204,727,260,100,'Вывод|успешен?')
line('74,727 20,727 20,563 204,563',1);t(48,707,'Да',21)
line('334,496 396,496 396,727 484,727',1);t(364,478,'Нет',21)
line('334,727 396,727');dot(396,727);t(364,709,'Нет',21)
box(613,727,258,70,'Сбой Demo: E4h|Ожидание',16)
line('596,422 596,535',1);t(686,479,'Возврат|при сбое',21)
box(596,573,304,76,'Сбой Monitor: E6h|Ожидание',16)
save('startup',787)

# Call hierarchy for a visible rectangle
for x,y,s in [(185,36,'TFT_FillRect'),(615,36,'fill_rect'),
              (185,152,'ST7789_SetAddressWindow'),(615,152,'ST7789_WriteColorRepeat'),
              (615,244,'write_pixels'),(185,244,'PanelBus_WriteColorRepeat'),
              (185,336,'SPI1_WriteColorRepeat')]:
    box(x,y,348,56,s,0,22)
for path in ['359,36 441,36','615,64 615,124','615,92 185,92 185,124',
             '615,180 615,216','441,244 359,244','185,272 185,308']:
    line(path,1)
dot(615,92)
t(385,78,'1. Задать окно',20)
t(518,110,'2. Передать цвет',20)
save('calls',374)
box(275,48,408,78,'Проверить RTT, принять|доступный байт')
line('275,87 275,129',1)
diamond(275,197,412,136,'Пакет принят|и верен?')
line('481,197 544,197',1);t(514,177,'Да')
box(669,197,250,92,'Обновить числа|и график')
line('669,243 669,309',1)
box(669,356,250,94,'LIVE: время,|ответ 06h',0,22)
line('275,265 275,288',1);t(309,275,'Нет')
diamond(275,356,414,136,'LIVE и ≥ 8 с|без верного|пакета?')
line('275,424 275,464',1);t(308,444,'Да')
box(275,505,410,82,'OFFLINE: потеря связи,|сброс истории')
line('68,356 19,356 19,48 71,48',1);t(46,337,'Нет',20)
line('275,546 275,579 19,579 19,356');line('669,403 669,579 275,579')
save('receive',592)
# screens.svg is rendered separately from RGB565 buffers by screens.py.

for x,s in [(120,'Сбор данных|в Windows'),(400,'Формирование|пакета и CRC'),(680,'OpenOCD|и RTT')]:box(x,55,218,88,s,0,22)
for x,s in [(120,'Графика и|драйвер ST7789'),(400,'Обновление|MonitorView_Draw'),(680,'Приём пакета|и проверка')]:box(x,224,218,88,s,0,21)
for p in ['229,55 291,55','509,55 571,55','571,224 509,224','291,224 229,224']:line(p,1)
line('680,99 680,180',2)
t(400,140,'ПК → МК: пакет 95 Б|МК → ПК: ответ 06h',20)
save('software',281)
# Functional diagram
box(400,337,786,466)
t(400,132,'STM32F103C8T6')
box(657,42,266,66,'ПК и ST-LINK')
box(147,213,218,85,'Память Flash|Код и шрифт')
box(400,213,202,85,'Ядро|процессора')
box(657,213,242,104,'ОЗУ: буфер RTT,|отсчёты и буфер|пикселей',0,21)
line('256,213 299,213',1);line('501,213 536,213',2)
line('657,75 657,161',2);t(708,134,'SWD')
box(147,350,218,76,'Таймер SysTick|1 мс')
box(400,350,202,76,'ФАПЧ, 60 МГц|Шина APB2',0,21)
line('299,350 256,350',1)
line('220,312 220,292 360,292 360,256',1)
line('400,312 400,256',1)
line('400,388 400,454',1)
t(368,421,'÷ 4',19)
box(147,495,218,82,'Выходы GPIO')
box(400,495,202,82,'SPI1|15 МГц')
box(657,495,222,82,'DMA1|Канал 3')
line('657,265 657,454',1);t(717,350,'Пиксели',20)
line('546,495 501,495',1)
line('322,256 322,272 22,272 22,421 147,421 147,454',1)
t(85,407,'Управление',18)
line('455,256 455,284 522,284 522,421 455,421 455,454',1)
t(571,302,'Команды',19)
box(275,682,465,90,'Контроллер ST7789|Память изображения')
box(675,682,222,90,'Матрица TFT|240 × 320')
line('147,536 147,637',1);line('400,536 400,637',1);line('508,682 564,682',1)
t(226,598,'CS, DC, RES',20);t(480,598,'SCK, MOSI',20)
save('functions',739)
from timing import generate
generate()
