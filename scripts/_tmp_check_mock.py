import sys
import esprima

src = r"d:\Documentos\GUI\ION\FW\Ionizadorv2\index.html"
with open(src, "r", encoding="utf-8") as f:
    t = f.read()

# Bloco <script> do mock = último '<script>' do arquivo
scriptOpen = t.rindex("<script>")
s = t.index("(function(){", scriptOpen)
end = t.index("</script>", s)
mock = t[s:end].rstrip()

try:
    esprima.parseScript(mock)
    print("ESPRIMA_OK (%d chars)" % len(mock))
except esprima.Error as e:
    col = getattr(e, "column", "?")
    print("ESPRIMA_ERR line=%s col=%s msg=%s" % (e.lineNumber, col, getattr(e, "description", e.message)))
    # Mostra a linha do mock onde o erro ocorre
    lines = mock.splitlines()
    ln = e.lineNumber - 1
    if 0 <= ln < len(lines):
        print(">>> " + lines[ln])
        print(">>> " + (" " * max(0, col-1)) + "^")
except Exception as e:
    print("OTHER_ERR:", type(e).__name__, e)