#let plot = {
  let data = csv("experiment/results.csv", row-type: dictionary)
  let series = data.filter(x => x.case == "merged")
  let reference = int(data.find(x => x.case == "separate").bytes)
  let x(i) = 15mm + i * 21mm
  let y(b) = (89 - b) * 2mm
  let thin = 0.18mm + black
  set text(size: 12pt)
  set par(first-line-indent: 0pt)
  block(width: 155mm, height: 88mm)[
    #place(top+left, dx: 14mm)[Объём передачи, байт]
    #for b in range(55, 86, step: 5) {
      place(top+left, dx: 4mm, dy: y(b)-2mm)[#b]
      place(top+left, dx: x(0), dy: y(b), line(length: 126mm, stroke: thin))
    }
    #for i in range(1, series.len()) {
      place(top+left, dx:x(i), dy:y(85), line(end:(0mm,60mm),stroke:thin))
    }
    #place(top+left, dx: x(0), dy: y(85), line(end:(0mm,60mm),stroke:0.5mm))
    #place(top+left, dx: x(0), dy: y(55), line(length:126mm,stroke:0.5mm))
    #place(top+left, dx: x(0), dy: y(reference), line(length:126mm,stroke:(paint:black,thickness:0.8mm,dash:"dashed")))
    #for (i,r) in series.enumerate() {
      let b = int(r.bytes)
      place(top+left, dx:x(i)-1mm, dy:72mm)[#i]
      if i > 0 {
        let last = int(series.at(i - 1).bytes)
        place(top+left,dx:x(i - 1),dy:y(last),line(end:(21mm,y(b)-y(last)),stroke:0.8mm))
      }
      place(top+left,dx:x(i)-1.2mm,dy:y(b)-1.2mm,circle(radius:1.2mm,fill:black))
    }
    #place(top+left,dx:18mm,dy:30mm,box(fill:white,inset:1mm)[Два окна])
    #place(top+left,dx:73mm,dy:12mm,box(fill:white,inset:1mm)[Одно окно])
    #place(top+center,dy:80mm)[Промежуток между областями, столбцов]
  ]
}
