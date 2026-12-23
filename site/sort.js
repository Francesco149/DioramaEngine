// click a column's head to sort the table; the page reads the same without it
document.documentElement.className = "js";
document.querySelectorAll("table.sort").forEach(function (t) {
  t.rows[0].querySelectorAll("th").forEach(function (th, c) {
    var up = false;
    th.title = "sort";
    th.onclick = function () {
      var rows = [].slice.call(t.rows, 1), sum = rows.filter(function (r) { return r.className === "sum"; });
      rows = rows.filter(function (r) { return r.className !== "sum"; });
      var key = function (r) { var s = r.cells[c].textContent.trim(), n = parseFloat(s.replace(/,/g, "")); return th.className === "n" ? (isNaN(n) ? -1 : n) : s.toLowerCase(); };
      up = !up;
      rows.sort(function (a, b) { var x = key(a), y = key(b); return (x < y ? -1 : x > y ? 1 : 0) * (up ? 1 : -1); });
      rows.concat(sum).forEach(function (r) { r.parentNode.appendChild(r); });
    };
  });
});
