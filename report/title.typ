#let titulnik(theme:"",subject:"",performers:"",group:"",manager:"",year:2026,consultant:"Карчевский С. Ф.") = page(numbering:none, margin:(left:30mm,right:20mm,y:20mm))[
  #set text(size:12pt,hyphenate:false)
  #set par(justify:false,first-line-indent:0pt,leading:.43em,spacing:.43em)
  #align(center)[
    #image("figures/emblem.jpg",width:24.85mm)
    #v(1mm)
    МИНОБРНАУКИ РОССИИ

    Федеральное государственное бюджетное образовательное учреждение\
    высшего образования\
    *«МИРЭА – Российский технологический университет»*
    #v(2mm)
    #text(size:16pt,weight:"bold")[РТУ МИРЭА]
    #v(2mm)
    #line(length:96%,stroke:.65pt)
    #v(1mm)
    Институт искусственного интеллекта (ИИИ)\
    Кафедра биокибернетических систем и технологий (БКСТ)
    #v(1mm)
    #line(length:96%,stroke:.65pt)
    #v(1fr)
    #text(size:16pt,weight:"bold")[КУРСОВАЯ РАБОТА]
    #v(2mm)
    по дисциплине «#subject»
    #v(6mm)
    Тема курсовой работы: «#theme».
  ]
  #v(1fr)
  #let field(value,caption) = block(width:100%)[
    #align(center)[#value]
    #v(-2pt)
    #line(length:100%,stroke:.5pt)
    #v(-2pt)
    #align(center,text(size:8pt,caption))
  ]
  #let sign(name,who,what,signature) = grid(columns:(55mm,1fr,34mm),column-gutter:3mm,align:(left,center,center),
    name,field(who,what),field(h(1pt)+box(height:8pt),signature))
  #sign([Студент группы],[#performers, #group],[(Ф.И.О., учебная группа)],[(подпись студента)])
  #v(5mm)
  #let degree = [(Ф.И.О., должность, звание, ученая степень)]
  #sign([Руководитель курсовой работы],[#manager, к.ф.-м.н.],degree,[(подпись руководителя)])
  #v(5mm)
  #sign([Консультант],[#consultant],degree,[(подпись консультанта)])
  #v(7mm)
  #let date = [«#box(width:8mm,stroke:(bottom:.5pt))» #box(width:31mm,stroke:(bottom:.5pt)) 20#box(width:7mm,stroke:(bottom:.5pt)) г.]
  #grid(columns:(89mm,1fr),row-gutter:6mm,[Курсовая работа представлена к защите],date,[Допущена к защите],date)
  #v(1fr)
]