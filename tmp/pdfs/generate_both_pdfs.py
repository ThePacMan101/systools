import os
import fitz
from reportlab.lib import colors
from reportlab.lib.enums import TA_JUSTIFY
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle, getSampleStyleSheet
from reportlab.lib.units import cm
from reportlab.graphics.shapes import Drawing, Line, Polygon, Rect, String
from reportlab.platypus import (
    CondPageBreak,
    KeepTogether,
    Paragraph,
    Preformatted,
    SimpleDocTemplate,
    Spacer,
    Table,
    TableStyle,
)

# Color Palette
NAVY = colors.HexColor("#1B365D")
BLUE_ACCENT = colors.HexColor("#2B6CB0")
TEAL_ACCENT = colors.HexColor("#2C7A7B")
SLATE_DARK = colors.HexColor("#2D3748")
SLATE_MUTED = colors.HexColor("#4A5568")
BG_LIGHT = colors.HexColor("#F7FAFC")
BG_CALLOUT = colors.HexColor("#EBF8FF")
BG_TEAL = colors.HexColor("#E6FFFA")
BG_CODE = colors.HexColor("#EDF2F7")
BG_WARN = colors.HexColor("#FFFAF0")
BORDER_GRAY = colors.HexColor("#CBD5E0")
BORDER_WARN = colors.HexColor("#DD6B20")


def count_lines(path):
    with open(path, "r", encoding="utf-8") as f:
        return sum(1 for _ in f)


def build_styles():
    styles = getSampleStyleSheet()
    styles.add(ParagraphStyle(name="CoverTitle", fontName="Helvetica-Bold", fontSize=20, leading=25, textColor=NAVY, spaceAfter=6))
    styles.add(ParagraphStyle(name="CoverSubtitle", fontName="Helvetica", fontSize=10.8, leading=15, textColor=SLATE_MUTED, spaceAfter=6))
    styles.add(ParagraphStyle(name="SectionHeading", fontName="Helvetica-Bold", fontSize=13.5, leading=18, textColor=NAVY, spaceBefore=12, spaceAfter=5, keepWithNext=True))
    styles.add(ParagraphStyle(name="SubHeading", fontName="Helvetica-Bold", fontSize=11, leading=14.5, textColor=BLUE_ACCENT, spaceBefore=8, spaceAfter=3.5, keepWithNext=True))
    styles.add(ParagraphStyle(name="Body", fontName="Helvetica", fontSize=9.6, leading=13.8, textColor=SLATE_DARK, alignment=TA_JUSTIFY, spaceAfter=4.5))
    styles.add(ParagraphStyle(name="BulletItem", fontName="Helvetica", fontSize=9.4, leading=13.3, textColor=SLATE_DARK, leftIndent=14, firstLineIndent=-8, spaceAfter=3))
    styles.add(ParagraphStyle(name="CalloutTitle", fontName="Helvetica-Bold", fontSize=9.6, leading=13, textColor=NAVY, spaceAfter=2))
    styles.add(ParagraphStyle(name="CalloutBody", fontName="Helvetica", fontSize=9.2, leading=13, textColor=SLATE_DARK))
    styles.add(ParagraphStyle(name="CodeBlock", fontName="Courier", fontSize=8.0, leading=11.0, textColor=colors.HexColor("#1A202C")))
    styles.add(ParagraphStyle(name="TableHeader", fontName="Helvetica-Bold", fontSize=8.6, leading=11.5, textColor=colors.white))
    styles.add(ParagraphStyle(name="TableCell", fontName="Helvetica", fontSize=8.4, leading=11.8, textColor=SLATE_DARK))
    styles.add(ParagraphStyle(name="QATitle", fontName="Helvetica-Bold", fontSize=9.6, leading=13.2, textColor=NAVY, spaceBefore=5, spaceAfter=2))
    styles.add(ParagraphStyle(name="QABody", fontName="Helvetica", fontSize=9.2, leading=13.2, textColor=SLATE_DARK, alignment=TA_JUSTIFY, spaceAfter=4.5))
    return styles


def make_callout(title, body_text, styles, width=16.6 * cm, bg=BG_CALLOUT, border=BLUE_ACCENT):
    content = [[Paragraph(title, styles["CalloutTitle"])], [Paragraph(body_text, styles["CalloutBody"])]]
    tbl = Table(content, colWidths=[width])
    tbl.setStyle(
        TableStyle(
            [
                ("BACKGROUND", (0, 0), (-1, -1), bg),
                ("LINEBEFORE", (0, 0), (0, -1), 3.5, border),
                ("TOPPADDING", (0, 0), (-1, 0), 6),
                ("BOTTOMPADDING", (0, 0), (-1, 0), 2),
                ("TOPPADDING", (0, 1), (-1, 1), 0),
                ("BOTTOMPADDING", (0, 1), (-1, 1), 6),
                ("LEFTPADDING", (0, 0), (-1, -1), 10),
                ("RIGHTPADDING", (0, 0), (-1, -1), 10),
            ]
        )
    )
    tbl.spaceAfter = 5
    return tbl


def make_code_box(code_text, styles, width=16.6 * cm):
    pre = Preformatted(code_text, styles["CodeBlock"])
    tbl = Table([[pre]], colWidths=[width])
    tbl.setStyle(
        TableStyle(
            [
                ("BACKGROUND", (0, 0), (-1, -1), BG_CODE),
                ("BOX", (0, 0), (-1, -1), 0.6, BORDER_GRAY),
                ("TOPPADDING", (0, 0), (-1, -1), 5.5),
                ("BOTTOMPADDING", (0, 0), (-1, -1), 5.5),
                ("LEFTPADDING", (0, 0), (-1, -1), 8),
                ("RIGHTPADDING", (0, 0), (-1, -1), 8),
            ]
        )
    )
    tbl.spaceAfter = 5
    return tbl


def draw_box(d, x, y, bw, bh, title, subtitle, fill=BG_LIGHT, stroke=NAVY):
    d.add(Rect(x, y, bw, bh, rx=5, ry=5, fillColor=fill, strokeColor=stroke, strokeWidth=1.1))
    d.add(String(x + bw / 2, y + bh - 12.5, title, fontName="Helvetica-Bold", fontSize=8.0, fillColor=NAVY, textAnchor="middle"))
    d.add(String(x + bw / 2, y + 5.5, subtitle, fontName="Helvetica", fontSize=7.0, fillColor=SLATE_MUTED, textAnchor="middle"))


def draw_arrow_down(d, x, y1, y2, color=BLUE_ACCENT):
    d.add(Line(x, y1, x, y2 + 4, strokeColor=color, strokeWidth=1.2))
    d.add(Polygon([x - 3.2, y2 + 5, x + 3.2, y2 + 5, x, y2], fillColor=color, strokeColor=color))


def draw_arrow_right(d, x1, y, x2, color=TEAL_ACCENT):
    d.add(Line(x1, y, x2 - 4, y, strokeColor=color, strokeWidth=1.2))
    d.add(Polygon([x2 - 5, y + 3.2, x2 - 5, y - 3.2, x2, y], fillColor=color, strokeColor=color))


def make_resources_detailed_diagram():
    w, h = 470, 222
    d = Drawing(w, h)
    cx, bw, bh = 10, 212, 31

    draw_box(d, cx, 185, bw, bh, "1. parse_args(argc, argv)", "Le -h e -v via getopt (padrao organize/backup)", fill=BG_CALLOUT)
    draw_arrow_down(d, cx + bw / 2, 185, 173)

    draw_box(d, cx, 142, bw, bh, "2. get_processes(&n_processes)", "Varre /proc/<pid>/status via openat() + fdopen()")
    draw_arrow_down(d, cx + bw / 2, 142, 130)

    draw_box(d, cx, 99, bw, bh, "3. fopen('resources.log', 'w')", "Abre log com permissao padrao (umask)")
    draw_arrow_down(d, cx + bw / 2, 99, 87)

    draw_box(d, cx, 56, bw, bh, "4. Loop setpwent() / getpwent()", "Para cada conta, chama report_user(...)", fill=BG_CALLOUT)
    draw_arrow_down(d, cx + bw / 2, 56, 44)

    draw_box(d, cx, 13, bw, bh, "5. free() + fclose(log_fp)", "Libera cache/processos e confirma em verde", fill=BG_TEAL, stroke=TEAL_ACCENT)

    rx, rbw = 262, 198
    d.add(Rect(rx - 8, 12, rbw + 16, 152, rx=6, ry=6, fillColor=colors.HexColor("#F8FAFC"), strokeColor=TEAL_ACCENT, strokeWidth=1.0, strokeDashArray=[3, 2]))
    d.add(String(rx + rbw / 2, 150, "Dentro de report_user()", fontName="Helvetica-Bold", fontSize=8.2, fillColor=TEAL_ACCENT, textAnchor="middle"))
    draw_arrow_right(d, cx + bw, 71, rx - 8)

    draw_box(d, rx, 112, rbw, 28, "getgrgid(user->pw_gid)", "Nome e GID do grupo principal", stroke=TEAL_ACCENT)
    draw_box(d, rx, 76, rbw, 28, "get_disk_usage(user->pw_dir)", "Cache + scan_dir() via fstatat (st_blocks / 2)", stroke=TEAL_ACCENT)
    draw_box(d, rx, 40, rbw, 28, "Filtra processes[i].uid == pw_uid", "Soma VmRSS (RAM) e lista PIDs/nomes", stroke=TEAL_ACCENT)
    d.add(String(rx + rbw / 2, 22, "Macro LOG_INFO() grava log + stdout (-v)", fontName="Helvetica-Oblique", fontSize=7.2, fillColor=SLATE_MUTED, textAnchor="middle"))
    return d


def make_organize_diagram():
    w, h = 470, 184
    d = Drawing(w, h)
    cx, bw, bh = 8, 210, 29

    draw_box(d, cx, 148, bw, bh, "1. parse_args(argc, argv)", "Le -h, -v, -t DIR, -n (alt. b), -s (alt. c)", fill=BG_CALLOUT)
    draw_arrow_down(d, cx + bw / 2, 148, 136)
    draw_box(d, cx, 106, bw, bh, "2. opendir(target_dir) + readdir()", "Ignora pastas e arquivos sem extensao")
    draw_arrow_down(d, cx + bw / 2, 106, 94)
    draw_box(d, cx, 64, bw, bh, "3. Alt. (a): mkdirat() + renameat()", "Cria subpasta <ext>/ e move arquivo O(1)", fill=BG_TEAL, stroke=TEAL_ACCENT)
    draw_arrow_down(d, cx + bw / 2, 64, 52)
    draw_box(d, cx, 22, bw, bh, "4. Registra extensions[] e n_moved[]", "Contabiliza quantos foram para cada pasta")

    rx, rbw = 256, 200
    d.add(Rect(rx - 8, 6, rbw + 16, 154, rx=6, ry=6, fillColor=colors.HexColor("#F8FAFC"), strokeColor=TEAL_ACCENT, strokeWidth=1.0, strokeDashArray=[3, 2]))
    d.add(String(rx + rbw / 2, 147, "Apos concluir (a): flags opcionais", fontName="Helvetica-Bold", fontSize=8.0, fillColor=TEAL_ACCENT, textAnchor="middle"))
    draw_arrow_right(d, cx + bw, 36, rx - 8)
    draw_box(d, rx, 108, rbw, 30, "Alt. (b) - se flag -n ativa:", "Imprime total movido para cada subpasta", fill=BG_CALLOUT, stroke=BLUE_ACCENT)
    draw_box(d, rx, 62, rbw, 32, "Alt. (c) - se flag -s ativa:", "Varre subpastas, coleta st_size (stack/heap)", fill=BG_CALLOUT, stroke=BLUE_ACCENT)
    draw_arrow_down(d, rx + rbw / 2, 62, 50)
    draw_box(d, rx, 16, rbw, 31, "Bubble Sort em indexes[]", "Imprime do maior para o menor (decrescente)", fill=BG_TEAL, stroke=TEAL_ACCENT)
    return d


def make_backup_diagram():
    w, h = 470, 145
    d = Drawing(w, h)
    cx, bw, bh = 8, 212, 29

    draw_box(d, cx, 110, bw, bh, "1. strftime() + parse_args()", "Valida ORIGDIR/DESTDIR e opcoes -l, -t, -v", fill=BG_CALLOUT)
    draw_arrow_down(d, cx + bw / 2, 110, 98)
    draw_box(d, cx, 68, bw, bh, "2. Se -l: openat('backup<ts>.log')", "Abre log em log_dir e inicializa log_fp")
    draw_arrow_down(d, cx + bw / 2, 68, 56)
    draw_box(d, cx, 26, bw, bh, "3. Abre ORIGDIR e cria/abre DESTDIR", "open(O_DIRECTORY) + fdopendir() + mkdir()", fill=BG_TEAL, stroke=TEAL_ACCENT)

    rx, rbw = 255, 205
    draw_arrow_right(d, cx + bw, 40, rx)
    draw_box(d, rx, 96, rbw, 32, "4. copy_dir(src, dst) recursivo", "fstatat(AT_SYMLINK_NOFOLLOW) em cada item", stroke=TEAL_ACCENT)
    draw_arrow_down(d, rx + rbw / 2, 96, 84, color=TEAL_ACCENT)
    draw_box(d, rx, 52, rbw, 31, "Se pasta: mkdirat() + recursao", "Se arquivo regular: chama copy_file() -> cp()", stroke=TEAL_ACCENT)
    draw_arrow_down(d, rx + rbw / 2, 52, 40, color=TEAL_ACCENT)
    draw_box(d, rx, 8, rbw, 31, "cp(): openat() + read()/write() 4 KiB", "LOG_INFO / LOG_INFO_FAIL (strerror)", fill=BG_CALLOUT, stroke=BLUE_ACCENT)
    return d


def make_resources_compact_diagram():
    w, h = 470, 145
    d = Drawing(w, h)
    cx, bw, bh = 8, 212, 29

    draw_box(d, cx, 110, bw, bh, "1. parse_args() + get_processes()", "Le /proc/<pid>/status via openat() 1 unica vez", fill=BG_CALLOUT)
    draw_arrow_down(d, cx + bw / 2, 110, 98)
    draw_box(d, cx, 68, bw, bh, "2. fopen('resources.log', 'w')", "Abre log direto (0644 via umask)")
    draw_arrow_down(d, cx + bw / 2, 68, 56)
    draw_box(d, cx, 26, bw, bh, "3. Loop setpwent() / getpwent()", "Chama report_user() para cada conta", fill=BG_TEAL, stroke=TEAL_ACCENT)

    rx, rbw = 255, 205
    draw_arrow_right(d, cx + bw, 40, rx)
    draw_box(d, rx, 96, rbw, 32, "4. Grupo + Disco (scan_dir)", "getgrgid() + cache + fstatat (st_blocks / 2)", stroke=TEAL_ACCENT)
    draw_arrow_down(d, rx + rbw / 2, 96, 84, color=TEAL_ACCENT)
    draw_box(d, rx, 52, rbw, 31, "5. RAM e Processos da Conta", "Filtra uid == pw_uid, soma VmRSS e lista PIDs", stroke=TEAL_ACCENT)
    draw_arrow_down(d, rx + rbw / 2, 52, 40, color=TEAL_ACCENT)
    draw_box(d, rx, 8, rbw, 31, "6. Macro LOG_INFO() + fclose()", "Grava log + stdout (-v) sem comandos externos", fill=BG_CALLOUT, stroke=BLUE_ACCENT)
    return d


def make_header_footer(left_header, right_header, margin_cm):
    def _hf(canvas, doc):
        canvas.saveState()
        page_num = canvas.getPageNumber()
        right_x = (21.0 - margin_cm) * cm
        left_x = margin_cm * cm
        if page_num > 1:
            canvas.setFont("Helvetica", 8)
            canvas.setFillColor(SLATE_MUTED)
            canvas.drawString(left_x, 28.35 * cm, left_header)
            canvas.drawRightString(right_x, 28.35 * cm, right_header)
            canvas.setStrokeColor(BORDER_GRAY)
            canvas.setLineWidth(0.5)
            canvas.line(left_x, 28.1 * cm, right_x, 28.1 * cm)

        canvas.setStrokeColor(BORDER_GRAY)
        canvas.setLineWidth(0.5)
        canvas.line(left_x, 1.5 * cm, right_x, 1.5 * cm)
        canvas.setFont("Helvetica", 8)
        canvas.setFillColor(SLATE_MUTED)
        canvas.drawString(left_x, 1.1 * cm, "Repositório: systools | Padrão C: gnu99 (POSIX/Linux)")
        canvas.drawRightString(right_x, 1.1 * cm, f"Página {page_num}")
        canvas.restoreState()
    return _hf


# =============================================================================
# PDF 1: RELATORIO INDIVIDUAL DE RESOURCES.C (ALTERNATIVA E)
# =============================================================================
def build_resources_pdf(output_path, res_lines):
    os.makedirs(os.path.dirname(output_path), exist_ok=True)
    styles = build_styles()
    doc = SimpleDocTemplate(
        output_path,
        pagesize=A4,
        leftMargin=2.2 * cm,
        rightMargin=2.2 * cm,
        topMargin=2.1 * cm,
        bottomMargin=1.9 * cm,
        title="Relatório de Documentação - resources.c (systools)",
        author="Documentação Técnica para Estudo",
    )
    W = 16.6 * cm
    story = []

    banner = Table(
        [
            [Paragraph("Relatório de Documentação Técnica<br/>Utilitário <font name='Courier'>resources</font> (Alternativa e)", styles["CoverTitle"])],
            [Paragraph("Guia completo de estudo sobre a implementação em C/POSIX puro para coleta de disco, RAM, processos e grupos de contas do sistema no repositório <b>systools</b>.", styles["CoverSubtitle"])],
        ],
        colWidths=[W],
    )
    banner.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, -1), BG_LIGHT), ("LINEBEFORE", (0, 0), (0, -1), 5, NAVY), ("TOPPADDING", (0, 0), (-1, 0), 10), ("BOTTOMPADDING", (0, -1), (-1, -1), 8), ("LEFTPADDING", (0, 0), (-1, -1), 14), ("RIGHTPADDING", (0, 0), (-1, -1), 12)]))
    story.append(banner)
    story.append(Spacer(1, 8))

    meta_table = Table(
        [
            [Paragraph("<b>Arquivo principal</b>", styles["TableCell"]), Paragraph(f"<font name='Courier'>resources.c</font> ({res_lines} linhas, C99/GNU99)", styles["TableCell"]), Paragraph("<b>Build / Git</b>", styles["TableCell"]), Paragraph("<font name='Courier'>build</font> + <font name='Courier'>.gitattributes</font> (LF)", styles["TableCell"])],
            [Paragraph("<b>Saída gerada</b>", styles["TableCell"]), Paragraph("<font name='Courier'>resources.log</font> (via <font name='Courier'>fopen</font>)", styles["TableCell"]), Paragraph("<b>Opções de CLI</b>", styles["TableCell"]), Paragraph("<font name='Courier'>-h</font> (ajuda) e <font name='Courier'>-v</font> (verboso)", styles["TableCell"])],
        ],
        colWidths=[3.2 * cm, 5.1 * cm, 3.0 * cm, 5.3 * cm],
    )
    meta_table.setStyle(TableStyle([("GRID", (0, 0), (-1, -1), 0.5, BORDER_GRAY), ("BACKGROUND", (0, 0), (0, -1), BG_CODE), ("BACKGROUND", (2, 0), (2, -1), BG_CODE), ("TOPPADDING", (0, 0), (-1, -1), 4.5), ("BOTTOMPADDING", (0, 0), (-1, -1), 4.5), ("LEFTPADDING", (0, 0), (-1, -1), 6), ("RIGHTPADDING", (0, 0), (-1, -1), 6)]))
    story.append(meta_table)
    story.append(Spacer(1, 8))

    story.append(Paragraph("1. Objetivo e Padronização com o Repositório", styles["SectionHeading"]))
    story.append(Paragraph("A alternativa (e) solicita um utilitário que informe, para cada usuário cadastrado no sistema, seu consumo de <b>disco</b>, consumo de <b>memória RAM</b>, <b>processos em execução</b> e o <b>grupo</b> ao qual pertence, registrando tudo em um arquivo de log conhecido (<font name='Courier'>resources.log</font>).", styles["Body"]))
    story.append(Paragraph("Para manter total uniformidade com <font name='Courier'>organize.c</font> e <font name='Courier'>backup.c</font>, <font name='Courier'>resources.c</font> foi escrito em <b>C/POSIX puro</b> (sem chamar comandos externos como <font name='Courier'>ps</font> ou <font name='Courier'>du</font>): segue a mesma ordem de arquivo (<font name='Courier'>usage</font>/<font name='Courier'>help</font> -> globais -> <font name='Courier'>parse_args</font> -> macro <font name='Courier'>LOG_INFO</font> -> auxiliares -> <font name='Courier'>main</font>), as mesmas macros de cores ANSI e a mesma família de chamadas <font name='Courier'>*at</font> (<font name='Courier'>openat</font>, <font name='Courier'>fstatat</font>, <font name='Courier'>fdopendir</font>, <font name='Courier'>dirfd</font>).", styles["Body"]))
    story.append(make_callout("Resumo rápido para explicar em 30 segundos:", "O programa lê todos os processos ativos direto do sistema de arquivos virtual <font name='Courier'>/proc/&lt;pid&gt;/status</font>, abre <font name='Courier'>resources.log</font> com <font name='Courier'>fopen()</font>, percorre as contas do sistema com <font name='Courier'>getpwent()</font>, busca o grupo principal com <font name='Courier'>getgrgid()</font>, mede o disco do diretório pessoal recursivamente com <font name='Courier'>openat</font>/<font name='Courier'>fstatat</font> (somando <font name='Courier'>st_blocks / 2</font>, no mesmo padrão de <font name='Courier'>backup.c</font>), soma o <font name='Courier'>VmRSS</font> dos processos daquela conta e grava tudo via macro <font name='Courier'>LOG_INFO()</font>.", styles, width=W))

    story.append(KeepTogether([
        Paragraph("2. Arquitetura e Fluxo de Execução", styles["SectionHeading"]),
        Paragraph("Toda a coleta acontece diretamente pelas interfaces POSIX e <font name='Courier'>/proc</font> do kernel Linux, sem subprocessos nem ruído em <font name='Courier'>stderr</font>:", styles["Body"]),
        make_resources_detailed_diagram(),
        Spacer(1, 5),
    ]))

    story.append(Paragraph("3. Estruturas de Dados, CLI e Macro LOG_INFO", styles["SectionHeading"]))
    story.append(Paragraph("O programa usa tipos simples de C (<font name='Courier'>uid_t</font>, <font name='Courier'>long</font>, <font name='Courier'>unsigned long</font>, <font name='Courier'>bool</font>) em duas estruturas claras: <font name='Courier'>struct process</font> para cada processo encontrado em <font name='Courier'>/proc</font> e <font name='Courier'>struct disk_cache_entry</font> para evitar varrer duas vezes diretórios compartilhados por várias contas de sistema:", styles["Body"]))
    story.append(make_code_box(
        "struct process {\n"
        "    uid_t uid;          // UID efetivo (2o campo de 'Uid:' em /proc/<pid>/status)\n"
        "    long pid;           // PID extraido do nome da pasta em /proc\n"
        "    unsigned long rss;  // Memoria RAM fisica em KiB ('VmRSS:')\n"
        "    char name[256];     // Nome do processo ('Name:')\n"
        "};\n\n"
        "struct disk_cache_entry {\n"
        "    char path[PATH_MAX]; unsigned long disk_kib; bool ok; bool partial;\n"
        "};",
        styles, width=W
    ))
    story.append(Paragraph("- <b>parse_args()</b>: usa <font name='Courier'>getopt(argc, argv, \":hv\")</font> com <font name='Courier'>opterr = 0</font> (idêntico a <font name='Courier'>organize.c</font> e <font name='Courier'>backup.c</font>), rejeitando opções inválidas ou argumentos extras (<font name='Courier'>optind &lt; argc</font>).", styles["BulletItem"]))
    story.append(Paragraph("- <b>Macro LOG_INFO(...)</b>: igual a <font name='Courier'>backup.c</font>, escreve em <font name='Courier'>log_fp</font> (<font name='Courier'>resources.log</font>) e, quando <font name='Courier'>OPTION_VERBOSE</font> (<font name='Courier'>-v</font>) está ativo, replica automaticamente em <font name='Courier'>stdout</font>.", styles["BulletItem"]))

    story.append(KeepTogether([
        Paragraph("4. Detalhamento Técnico das Funções", styles["SectionHeading"]),
        Paragraph("4.1 Leitura de processos via /proc: get_processes() e read_proc_status()", styles["SubHeading"]),
        Paragraph("No Linux, cada processo ativo possui uma pasta numérica em <font name='Courier'>/proc/&lt;pid&gt;/</font>. O programa abre <font name='Courier'>/proc</font> com <font name='Courier'>opendir(\"/proc\")</font>, filtra nomes numéricos com <font name='Courier'>is_number()</font> e abre <font name='Courier'>status</font> usando descritores relativos:", styles["Body"]),
        make_code_box(
            "int pid_fd = openat(proc_fd, pid_str, O_RDONLY | O_DIRECTORY);\n"
            "int status_fd = openat(pid_fd, \"status\", O_RDONLY);\n"
            "FILE *fp = fdopen(status_fd, \"r\");",
            styles, width=W
        ),
    ]))
    story.append(Paragraph("- <b>Campos lidos de /proc/&lt;pid&gt;/status</b>: <font name='Courier'>Name:</font> (nome do comando), <font name='Courier'>Uid:</font> (pega o 2o número, que é o <b>UID efetivo</b>) e <font name='Courier'>VmRSS:</font> (RAM física residente em KiB; threads de kernel não têm essa linha e ficam com <font name='Courier'>0 KiB</font>).", styles["BulletItem"]))
    story.append(Paragraph("- <b>Tolerância a processos efêmeros e realloc()</b>: se um processo terminar entre <font name='Courier'>readdir()</font> e <font name='Courier'>openat()</font>, <font name='Courier'>read_proc_status()</font> simplesmente retorna <font name='Courier'>false</font> e segue adiante. O vetor dinâmico começa com 128 posições e dobra (<font name='Courier'>capacity * 2</font>) via <font name='Courier'>realloc()</font>.", styles["BulletItem"]))

    story.append(Paragraph("4.2 Cálculo recursivo de disco e cache: scan_dir() e get_disk_usage()", styles["SubHeading"]))
    story.append(Paragraph("A travessia de diretórios segue exatamente o mesmo padrão recursivo de <font name='Courier'>copy_dir()</font> em <font name='Courier'>backup.c</font>:", styles["Body"]))
    story.append(Paragraph("1. <b>Verificação inicial</b>: <font name='Courier'>stat(home, &amp;st)</font> verifica se o caminho existe e é diretório (<font name='Courier'>S_ISDIR</font>) seguindo symlink no próprio caminho (como <font name='Courier'>/bin -&gt; /usr/bin</font>), e <font name='Courier'>open(home, O_RDONLY | O_DIRECTORY)</font> verifica se há permissão de leitura. Se falhar (ex.: <font name='Courier'>/root</font> ou <font name='Courier'>/nonexistent</font>), retorna <font name='Courier'>false</font> e grava <font name='Courier'>Disk: unavailable</font>.", styles["BulletItem"]))
    story.append(Paragraph("2. <b>Soma de blocos (scan_dir)</b>: usa <font name='Courier'>fstatat(dirfd(dir), ep-&gt;d_name, &amp;st, AT_SYMLINK_NOFOLLOW)</font> para não entrar em loops de links simbólicos, ignora montagens em outros sistemas de arquivos (<font name='Courier'>st.st_dev != root_dev</font>, equivalente ao <font name='Courier'>du -x</font>) e soma <font name='Courier'>st.st_blocks</font> (blocos POSIX de 512 bytes). No final, <font name='Courier'>blocks / 2</font> converte para <b>KiB</b> (batendo exatamente com <font name='Courier'>du -skHx</font>).", styles["BulletItem"]))
    story.append(Paragraph("3. <b>Permissão parcial e cache</b>: se alguma subpasta interna negar acesso (ex.: <font name='Courier'>/run/systemd</font> ou pasta de <font name='Courier'>root</font> dentro de um home), marca <font name='Courier'>*partial = true</font> e exibe <font name='Courier'>KiB (partial)</font> sem perder o restante. O cache global <font name='Courier'>disk_cache</font> guarda caminhos já calculados para não varrer <font name='Courier'>/bin</font> ou <font name='Courier'>/run/systemd</font> várias vezes.", styles["BulletItem"]))

    story.append(Paragraph("4.3 Relatório por conta: report_user() e main()", styles["SubHeading"]))
    story.append(Paragraph("Em <font name='Courier'>main()</font>, <font name='Courier'>setpwent()</font> / <font name='Courier'>getpwent()</font> / <font name='Courier'>endpwent()</font> percorrem todas as contas cadastradas. Para cada conta, <font name='Courier'>report_user()</font> consulta o grupo principal com <font name='Courier'>getgrgid(user-&gt;pw_gid)</font>, obtém o disco via <font name='Courier'>get_disk_usage()</font>, soma o <font name='Courier'>rss</font> dos processos onde <font name='Courier'>processes[i].uid == user-&gt;pw_uid</font> e grava via <font name='Courier'>LOG_INFO()</font>. Ao final, libera <font name='Courier'>disk_cache</font> e <font name='Courier'>processes</font> e fecha <font name='Courier'>log_fp</font> verificando <font name='Courier'>ferror()</font>.", styles["Body"]))

    cmd_table = Table(
        [
            [Paragraph("<b>Comando</b>", styles["TableHeader"]), Paragraph("<b>O que faz</b>", styles["TableHeader"])],
            [Paragraph("<font name='Courier'>./build</font>", styles["TableCell"]), Paragraph("Compila <font name='Courier'>organize</font>, <font name='Courier'>backup</font> e <font name='Courier'>resources</font> em <font name='Courier'>bin/</font> (use <font name='Courier'>./build -Werror</font> para checagem estrita).", styles["TableCell"])],
            [Paragraph("<font name='Courier'>./bin/resources</font>", styles["TableCell"]), Paragraph("Gera <font name='Courier'>resources.log</font> no diretório atual sem ruído em <font name='Courier'>stderr</font> e confirma em verde.", styles["TableCell"])],
            [Paragraph("<font name='Courier'>./bin/resources -v</font>", styles["TableCell"]), Paragraph("Gera <font name='Courier'>resources.log</font> e exibe o relatório completo simultaneamente no terminal.", styles["TableCell"])],
            [Paragraph("<font name='Courier'>./bin/resources -h</font>", styles["TableCell"]), Paragraph("Exibe a mensagem de ajuda e opções disponíveis.", styles["TableCell"])],
        ],
        colWidths=[4.6 * cm, 12.0 * cm],
    )
    cmd_table.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, 0), NAVY), ("GRID", (0, 0), (-1, -1), 0.5, BORDER_GRAY), ("ROWBACKGROUNDS", (0, 1), (-1, -1), [colors.white, BG_LIGHT]), ("TOPPADDING", (0, 0), (-1, -1), 4.5), ("BOTTOMPADDING", (0, 0), (-1, -1), 4.5), ("LEFTPADDING", (0, 0), (-1, -1), 7), ("RIGHTPADDING", (0, 0), (-1, -1), 7)]))

    story.append(KeepTogether([
        Paragraph("5. Compilação, Execução e Exemplo de Saída", styles["SectionHeading"]),
        Paragraph("O script <font name='Courier'>build</font> usa <font name='Courier'>set -e</font> e é mantido com quebras de linha LF pelo arquivo <font name='Courier'>.gitattributes</font> (<font name='Courier'>build text eol=lf</font>).", styles["Body"]),
        cmd_table,
        Spacer(1, 5),
    ]))

    story.append(KeepTogether([
        Paragraph("Exemplo de saída gerada em resources.log:", styles["SubHeading"]),
        make_code_box(
            "Disk usage is measured in each user's home directory.\n"
            "RAM is the sum of process RSS by effective UID.\n\n"
            "User: root (UID 0)\n"
            "Group: root (GID 0)\n"
            "Home: /root\n"
            "Disk: unavailable\n"
            "RAM: 524128 KiB\n"
            "Processes: 2\n"
            "    1 systemd (10944 KiB)\n"
            "    65 systemd-journal (14208 KiB)\n\n"
            "User: systemd-network (UID 100)\n"
            "Group: systemd-network (GID 102)\n"
            "Home: /run/systemd\n"
            "Disk: 196 KiB (partial)\n"
            "RAM: 0 KiB\n"
            "Processes: 0",
            styles, width=W
        ),
    ]))

    story.append(CondPageBreak(6 * cm))
    story.append(Paragraph("6. Guia de Perguntas e Respostas (Para Apresentação)", styles["SectionHeading"]))
    qas = [
        ("P1: Por que ler /proc e usar fstatat() em vez de chamar 'ps' e 'du' com system()/popen()?",
         "Para manter exatamente o mesmo padrão de <font name='Courier'>organize.c</font> e <font name='Courier'>backup.c</font>, que são 100% C/POSIX sem depender de utilitários externos. Além de evitar criação de subprocessos, riscos de shell e ruído em <font name='Courier'>stderr</font>, a leitura direta de <font name='Courier'>/proc/&lt;pid&gt;/status</font> e <font name='Courier'>st.st_blocks</font> é mais rápida e mostra uso real das chamadas do kernel."),
        ("P2: Por que dividir st_blocks por 2 para obter KiB?",
         "No padrão POSIX, o campo <font name='Courier'>st.st_blocks</font> da <font name='Courier'>struct stat</font> representa o espaço realmente alocado em disco em unidades de <b>512 bytes</b> (independente do tamanho de bloco do filesystem). Como 1 KiB = 1024 bytes = 2 blocos de 512 bytes, <font name='Courier'>blocks / 2</font> resulta no consumo exato em KiB."),
        ("P3: Para que servem AT_SYMLINK_NOFOLLOW e a checagem st.st_dev != root_dev em scan_dir()?",
         "<font name='Courier'>AT_SYMLINK_NOFOLLOW</font> impede seguir links simbólicos internos (evitando loops infinitos ou contagem duplicada). Já <font name='Courier'>st.st_dev != root_dev</font> mantém a varredura dentro do mesmo sistema de arquivos (igual ao <font name='Courier'>du -x</font>), impedindo entrar em <font name='Courier'>/proc</font>, <font name='Courier'>/sys</font> ou discos montados."),
        ("P4: Como o programa descobre a RAM e o dono de cada processo em /proc/<pid>/status?",
         "Cada diretório numérico em <font name='Courier'>/proc</font> corresponde a um PID. Dentro do arquivo virtual <font name='Courier'>status</font>, lemos <font name='Courier'>Name:</font>, o segundo campo de <font name='Courier'>Uid:</font> (UID efetivo) e <font name='Courier'>VmRSS:</font> (memória RAM física residente em KiB)."),
        ("P5: O que acontece quando um diretório home não existe ou tem uma subpasta sem permissão?",
         "Se o home não existir ou não puder ser aberto (ex.: <font name='Courier'>/root</font>), <font name='Courier'>get_disk_usage()</font> retorna <font name='Courier'>false</font> e imprime <font name='Courier'>Disk: unavailable</font>. Se o home for legível mas alguma subpasta negar acesso, marca <font name='Courier'>partial = true</font> e imprime <font name='Courier'>KiB (partial)</font>, preservando o restante da medição."),
    ]
    for q, a in qas:
        story.append(KeepTogether([Paragraph(q, styles["QATitle"]), Paragraph(a, styles["QABody"])]))

    story.append(KeepTogether([
        Paragraph("7. Mapa Rápido de Funções e Chamadas POSIX", styles["SectionHeading"]),
        Table(
            [
                [Paragraph("<b>Função / API</b>", styles["TableHeader"]), Paragraph("<b>Cabeçalho</b>", styles["TableHeader"]), Paragraph("<b>Papel em resources.c</b>", styles["TableHeader"])],
                [Paragraph("<font name='Courier'>getopt</font>", styles["TableCell"]), Paragraph("<font name='Courier'>&lt;getopt.h&gt;</font>", styles["TableCell"]), Paragraph("Processa as opções <font name='Courier'>-h</font> e <font name='Courier'>-v</font> da linha de comando.", styles["TableCell"])],
                [Paragraph("<font name='Courier'>setpwent / getpwent / getgrgid</font>", styles["TableCell"]), Paragraph("<font name='Courier'>&lt;pwd.h&gt;, &lt;grp.h&gt;</font>", styles["TableCell"]), Paragraph("Enumera todas as contas do sistema e traduz <font name='Courier'>pw_gid</font> para o nome do grupo.", styles["TableCell"])],
                [Paragraph("<font name='Courier'>opendir / openat / fdopen</font>", styles["TableCell"]), Paragraph("<font name='Courier'>&lt;dirent.h&gt;, &lt;fcntl.h&gt;, &lt;stdio.h&gt;</font>", styles["TableCell"]), Paragraph("Lê <font name='Courier'>/proc/&lt;pid&gt;/status</font> (<font name='Courier'>Name</font>, <font name='Courier'>Uid</font>, <font name='Courier'>VmRSS</font>) de todos os processos.", styles["TableCell"])],
                [Paragraph("<font name='Courier'>stat / open / fdopendir / fstatat</font>", styles["TableCell"]), Paragraph("<font name='Courier'>&lt;sys/stat.h&gt;, &lt;fcntl.h&gt;, &lt;dirent.h&gt;</font>", styles["TableCell"]), Paragraph("Percorre cada pasta home sem seguir symlinks somando <font name='Courier'>st_blocks</font>.", styles["TableCell"])],
                [Paragraph("<font name='Courier'>fopen / fprintf / fclose</font>", styles["TableCell"]), Paragraph("<font name='Courier'>&lt;stdio.h&gt;</font>", styles["TableCell"]), Paragraph("Grava <font name='Courier'>resources.log</font> e (com <font name='Courier'>-v</font>) imprime no terminal via <font name='Courier'>LOG_INFO</font>.", styles["TableCell"])],
                [Paragraph("<font name='Courier'>realloc / free</font>", styles["TableCell"]), Paragraph("<font name='Courier'>&lt;stdlib.h&gt;</font>", styles["TableCell"]), Paragraph("Gerencia os vetores dinâmicos de processos e de cache de disco.", styles["TableCell"])],
            ],
            colWidths=[5.4 * cm, 4.2 * cm, 7.0 * cm],
            style=TableStyle([("BACKGROUND", (0, 0), (-1, 0), NAVY), ("GRID", (0, 0), (-1, -1), 0.5, BORDER_GRAY), ("ROWBACKGROUNDS", (0, 1), (-1, -1), [colors.white, BG_LIGHT]), ("VALIGN", (0, 0), (-1, -1), "TOP"), ("TOPPADDING", (0, 0), (-1, -1), 4), ("BOTTOMPADDING", (0, 0), (-1, -1), 4), ("LEFTPADDING", (0, 0), (-1, -1), 6), ("RIGHTPADDING", (0, 0), (-1, -1), 6)]),
        ),
    ]))

    hf = make_header_footer("systools - Documentação Técnica de resources.c (Alternativa e)", "Guia de Estudo", 2.2)
    doc.build(story, onFirstPage=hf, onLaterPages=hf)


# =============================================================================
# PDF 2: RELATORIO COMPLETO DE TODAS AS ALTERNATIVAS (a, b, c, d, e)
# =============================================================================
def build_all_alternatives_pdf(output_path, org_lines, bak_lines, res_lines):
    os.makedirs(os.path.dirname(output_path), exist_ok=True)
    styles = build_styles()
    doc = SimpleDocTemplate(
        output_path,
        pagesize=A4,
        leftMargin=2.0 * cm,
        rightMargin=2.0 * cm,
        topMargin=2.0 * cm,
        bottomMargin=1.85 * cm,
        title="Relatório Completo - Todas as Alternativas (systools)",
        author="Guia de Estudo e Apresentação",
    )
    W = 17.0 * cm
    story = []

    banner = Table(
        [
            [Paragraph("Relatório Completo de Documentação Técnica<br/>Alternativas (a), (b), (c), (d) e (e) - <font name='Courier'>systools</font>", styles["CoverTitle"])],
            [Paragraph("Material de estudo unificado para explicar o funcionamento interno, estruturas de dados e chamadas de sistema POSIX de todos os utilitários da atividade.", styles["CoverSubtitle"])],
        ],
        colWidths=[W],
    )
    banner.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, -1), BG_LIGHT), ("LINEBEFORE", (0, 0), (0, -1), 5, NAVY), ("TOPPADDING", (0, 0), (-1, 0), 10), ("BOTTOMPADDING", (0, -1), (-1, -1), 8), ("LEFTPADDING", (0, 0), (-1, -1), 14), ("RIGHTPADDING", (0, 0), (-1, -1), 12)]))
    story.append(banner)
    story.append(Spacer(1, 8))

    story.append(Paragraph("1. Mapa Geral da Atividade e Arquitetura Unificada", styles["SectionHeading"]))
    story.append(Paragraph("Todo o repositório <b>systools</b> foi construído em <b>C padrão GNU99 puro sobre APIs POSIX do Linux</b> (sem depender de comandos externos como <font name='Courier'>mv</font>, <font name='Courier'>cp</font>, <font name='Courier'>du</font> ou <font name='Courier'>ps</font>), compilado via <font name='Courier'>./build</font> (<font name='Courier'>-pedantic -std=gnu99 -Wall -Wextra</font>) e mantido com quebras de linha LF por <font name='Courier'>.gitattributes</font>:", styles["Body"]))

    map_table = Table(
        [
            [Paragraph("<b>Alt.</b>", styles["TableHeader"]), Paragraph("<b>Requisito do Enunciado</b>", styles["TableHeader"]), Paragraph("<b>Arquivo / Flag</b>", styles["TableHeader"]), Paragraph("<b>Principais Chamadas POSIX</b>", styles["TableHeader"])],
            [Paragraph("<b>(a)</b>", styles["TableCell"]), Paragraph("Organizar arquivos de um diretório em subpastas de acordo com suas extensões.", styles["TableCell"]), Paragraph("<font name='Courier'>organize.c</font><br/>(<font name='Courier'>bin/organize</font>)", styles["TableCell"]), Paragraph("<font name='Courier'>opendir, readdir, fstatat, mkdirat, openat, renameat</font>", styles["TableCell"])],
            [Paragraph("<b>(b)</b>", styles["TableCell"]), Paragraph("Se (a) foi efetuada, informar quantos arquivos existem/foram movidos em cada pasta.", styles["TableCell"]), Paragraph("<font name='Courier'>organize.c</font><br/>flag <font name='Courier'>-n</font>", styles["TableCell"]), Paragraph("Contadores em memória (<font name='Courier'>extensions[][]</font> e <font name='Courier'>n_moved[]</font>)", styles["TableCell"])],
            [Paragraph("<b>(c)</b>", styles["TableCell"]), Paragraph("Se (a) foi efetuada, informar os tamanhos dos arquivos em ordem decrescente.", styles["TableCell"]), Paragraph("<font name='Courier'>organize.c</font><br/>flag <font name='Courier'>-s</font>", styles["TableCell"]), Paragraph("<font name='Courier'>openat, fdopendir, fstatat</font> (<font name='Courier'>st_size</font>) + ordenação por índices", styles["TableCell"])],
            [Paragraph("<b>(d)</b>", styles["TableCell"]), Paragraph("Copiar arquivos de origem para backup, gerando relatório de cópia e falhas.", styles["TableCell"]), Paragraph("<font name='Courier'>backup.c</font><br/>(<font name='Courier'>-l, -t, -v</font>)", styles["TableCell"]), Paragraph("<font name='Courier'>openat, mkdirat, fstatat, read, write, strftime</font>", styles["TableCell"])],
            [Paragraph("<b>(e)</b>", styles["TableCell"]), Paragraph("Relatar disco, RAM, processos e grupo de cada usuário em log conhecido.", styles["TableCell"]), Paragraph("<font name='Courier'>resources.c</font><br/>(<font name='Courier'>resources.log</font>)", styles["TableCell"]), Paragraph("<font name='Courier'>getpwent, getgrgid, openat(/proc), fstatat(st_blocks)</font>", styles["TableCell"])],
        ],
        colWidths=[1.1 * cm, 6.2 * cm, 3.3 * cm, 6.4 * cm],
    )
    map_table.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, 0), NAVY), ("GRID", (0, 0), (-1, -1), 0.5, BORDER_GRAY), ("ROWBACKGROUNDS", (0, 1), (-1, -1), [colors.white, BG_LIGHT]), ("VALIGN", (0, 0), (-1, -1), "TOP"), ("TOPPADDING", (0, 0), (-1, -1), 4.5), ("BOTTOMPADDING", (0, 0), (-1, -1), 4.5), ("LEFTPADDING", (0, 0), (-1, -1), 5.5), ("RIGHTPADDING", (0, 0), (-1, -1), 5.5)]))
    story.append(map_table)
    story.append(Spacer(1, 7))

    story.append(Paragraph("1.1 Padrões rigorosamente compartilhados nos três utilitários", styles["SubHeading"]))
    story.append(Paragraph("- <b>Mesma estrutura de código</b>: macros de cores ANSI (<font name='Courier'>RE/GR/YE/BL/NO/CLR</font>) -> <font name='Courier'>usage()</font> -> <font name='Courier'>help()</font> -> globais <font name='Courier'>OPTION_*</font> -> <font name='Courier'>parse_args()</font> com <font name='Courier'>getopt()</font> e <font name='Courier'>opterr = 0</font> -> macro <font name='Courier'>LOG_INFO</font> -> auxiliares -> <font name='Courier'>main()</font>.", styles["BulletItem"]))
    story.append(Paragraph("- <b>Mesma família de chamadas POSIX relativas (*at)</b>: todos os três arquivos usam <font name='Courier'>opendir</font>, <font name='Courier'>openat</font>, <font name='Courier'>fdopendir</font>, <font name='Courier'>fstatat</font> e <font name='Courier'>dirfd</font>, dispensando concatenação manual de caminhos e prevenindo condições de corrida.", styles["BulletItem"]))
    story.append(Paragraph("- <b>Zero comandos externos</b>: organização, backup, leitura de processos e medição de disco são feitos integralmente em C usando syscalls do Linux e <font name='Courier'>/proc</font>. O arquivo <font name='Courier'>usage.c</font> permanece apenas como rascunho inicial comentado no <font name='Courier'>build</font>.", styles["BulletItem"]))

    # SECTION 2: organize.c
    story.append(KeepTogether([
        Paragraph("2. Alternativas (a), (b) e (c) - Utilitário organize (organize.c)", styles["SectionHeading"]),
        Paragraph(f"As três primeiras alternativas estão unificadas em <font name='Courier'>organize.c</font> ({org_lines} linhas), pois (b) e (c) dependem de (a). Aceita <font name='Courier'>-t DIRECTORY</font> (padrão <font name='Courier'>.</font>), <font name='Courier'>-n</font> (alt. b), <font name='Courier'>-s</font> (alt. c), <font name='Courier'>-v</font> e <font name='Courier'>-h</font>.", styles["Body"]),
        make_organize_diagram(),
        Spacer(1, 4),
    ]))
    story.append(make_callout("Como explicar o organize.c em 30 segundos para a professora:", "O programa abre o diretório alvo, lê cada entrada com <font name='Courier'>readdir</font>, descobre a extensão procurando o último ponto no nome do arquivo, cria a subpasta correspondente com <font name='Courier'>mkdirat</font> e move o arquivo instantaneamente com <font name='Courier'>renameat</font> (alternativa a). Se o usuário passar <font name='Courier'>-n</font>, imprime o contador de arquivos movidos por pasta (alternativa b). Se passar <font name='Courier'>-s</font>, lê o tamanho de cada arquivo nas subpastas, ordena por um vetor de índices e imprime do maior para o menor (alternativa c).", styles, width=W))

    story.append(Paragraph("2.1 Alternativa (a): Extração da extensão e movimentação com renameat()", styles["SubHeading"]))
    story.append(make_code_box(
        "size_t initial_pos = len - 1;\n"
        "while (initial_pos > 0 && file_name[initial_pos] != '.')\n"
        "    initial_pos--;\n"
        "if (initial_pos == 0) return NULL; // sem extensao ou arquivo oculto (.bashrc)\n"
        "return file_name + initial_pos + 1; // ponteiro logo apos o '.'",
        styles, width=W
    ))
    story.append(Paragraph("- <b>Busca de trás para frente</b>: em <font name='Courier'>relatorio.final.pdf</font>, o último ponto captura <font name='Courier'>pdf</font>; se <font name='Courier'>initial_pos == 0</font>, arquivos ocultos (<font name='Courier'>.gitignore</font>) ou sem extensão retornam <font name='Courier'>NULL</font> e são ignorados.", styles["BulletItem"]))
    story.append(Paragraph("- <b>Movimentação O(1)</b>: pula diretórios com <font name='Courier'>S_ISDIR</font>, cria a pasta com <font name='Courier'>mkdirat(..., 0755)</font> e move com <font name='Courier'>renameat()</font>, alterando apenas a referência de diretório no mesmo filesystem sem copiar bytes.", styles["BulletItem"]))

    story.append(Paragraph("2.2 Alternativa (b) (-n) e Alternativa (c) (-s)", styles["SubHeading"]))
    story.append(Paragraph("- <b>Contagem (-n)</b>: mantém <font name='Courier'>extensions[64][32]</font> e <font name='Courier'>n_moved[64]</font> sincronizados pelo índice (<font name='Courier'>check_contains()</font>/<font name='Courier'>get_idx()</font>), formatando singular/plural (<font name='Courier'>file</font> vs <font name='Courier'>files</font>) com vírgulas e <font name='Courier'>and</font>.", styles["BulletItem"]))
    story.append(Paragraph("- <b>Tamanhos decrescentes (-s)</b>: usa alocação híbrida (<i>stack</i> até 128 arquivos; <i>heap</i> com <font name='Courier'>calloc</font>/<font name='Courier'>realloc</font> acima disso), aplica Bubble Sort com parada antecipada apenas sobre um vetor de índices <font name='Courier'>indexes[]</font> (sem copiar strings) e imprime de trás para frente (<font name='Courier'>n_files - 1</font> até <font name='Courier'>0</font>) alinhado com <font name='Courier'>%0*zu</font>.", styles["BulletItem"]))
    story.append(make_callout("Detalhe de revisão em organize.c (caso a professora pergunte):", "Na linha 310 (ramo acima de 128 arquivos), o código original indexa <font name='Courier'>files_sizes[n_files++]</font> em vez de <font name='Courier'>files_sizes_heap[n_files++]</font>. Para diretórios de teste normais (até 128 arquivos) funciona na stack; se ela perguntar sobre escalabilidade, você já sabe exatamente onde corrigir.", styles, width=W, bg=BG_WARN, border=BORDER_WARN))

    # SECTION 3: backup.c
    story.append(KeepTogether([
        Paragraph("3. Alternativa (d) - Backup de Diretório e Relatório (backup.c)", styles["SectionHeading"]),
        Paragraph(f"O utilitário <font name='Courier'>backup.c</font> ({bak_lines} linhas) faz cópia recursiva de diretórios via syscalls POSIX. Aceita <font name='Courier'>bin/backup [OPÇÕES] ORIGDIR [DESTDIR]</font> (padrão <font name='Courier'>./&lt;ORIGDIR&gt;.backup</font> se omitido).", styles["Body"]),
        make_backup_diagram(),
        Spacer(1, 4),
    ]))
    story.append(make_callout("Como explicar o backup.c em 30 segundos para a professora:", "O programa gera um timestamp com <font name='Courier'>strftime</font> para o arquivo <font name='Courier'>backup&lt;timestamp&gt;.log</font> (com <font name='Courier'>-l</font>), percorre recursivamente a árvore de origem com <font name='Courier'>copy_dir()</font> sem seguir symlinks (<font name='Courier'>AT_SYMLINK_NOFOLLOW</font>), recria pastas com <font name='Courier'>mkdirat</font> e copia arquivos regulares em blocos de 4 KiB via <font name='Courier'>openat</font>/<font name='Courier'>read</font>/<font name='Courier'>write</font>, registrando qualquer falha com <font name='Courier'>strerror(errno)</font>.", styles, width=W))

    story.append(Paragraph("3.1 CLI, Macros de Log e Cópia Segura (cp / copy_dir)", styles["SubHeading"]))
    story.append(Paragraph("- <b>Flags</b>: <font name='Courier'>-l</font> cria <font name='Courier'>backup&lt;YYYYMMDDHHMMSS&gt;.log</font>; <font name='Courier'>-t LOG_DIR</font> muda a pasta do log (exige <font name='Courier'>-l</font>); <font name='Courier'>-v</font> exibe o nome do log e cada ação colorida em verde/vermelho.", styles["BulletItem"]))
    story.append(Paragraph("- <b>Macros variádicas e cópia</b>: <font name='Courier'>LOG_INFO</font>/<font name='Courier'>LOG_INFO_FAIL</font> gravam no log e em <font name='Courier'>stdout</font>; <font name='Courier'>cp()</font> copia blocos de <font name='Courier'>4096</font> bytes preservando permissões (<font name='Courier'>mode &amp; 0777</font>) e salvando <font name='Courier'>errno</font> antes de <font name='Courier'>close()</font>. O script <font name='Courier'>./test-backup</font> valida com <font name='Courier'>diff dir1 dir2</font>.", styles["BulletItem"]))
    story.append(make_callout("Ponto de atenção no backup.c frente ao enunciado (d):", "No código atual, o relatório registra caminhos copiados e motivos de falha (<font name='Courier'>strerror(errno)</font>), mas não imprime dono nem data de criação de cada arquivo individual. <b>Se a professora perguntar como adicionar:</b> como <font name='Courier'>copy_dir()</font> já preenche <font name='Courier'>struct stat st</font>, basta usar <font name='Courier'>getpwuid(st.st_uid)-&gt;pw_name</font> e <font name='Courier'>strftime()</font> sobre <font name='Courier'>st.st_mtime</font> na chamada <font name='Courier'>LOG_INFO</font>.", styles, width=W, bg=BG_WARN, border=BORDER_WARN))

    # SECTION 4: resources.c (PURE POSIX!)
    story.append(KeepTogether([
        Paragraph("4. Alternativa (e) - Recursos por Usuário do Sistema (resources.c)", styles["SectionHeading"]),
        Paragraph(f"O utilitário <font name='Courier'>resources.c</font> ({res_lines} linhas) segue exatamente o mesmo estilo de <font name='Courier'>organize.c</font> e <font name='Courier'>backup.c</font> e grava em <font name='Courier'>resources.log</font> o grupo principal, consumo de disco do home, soma de RAM (RSS) e processos ativos de cada conta cadastrada.", styles["Body"]),
        make_resources_compact_diagram(),
        Spacer(1, 4),
    ]))
    story.append(make_callout("Como explicar o resources.c em 30 segundos para a professora:", "Sem depender de <font name='Courier'>ps</font> nem <font name='Courier'>du</font>, o programa lê todos os processos ativos diretamente de <font name='Courier'>/proc/&lt;pid&gt;/status</font>, abre <font name='Courier'>resources.log</font> com <font name='Courier'>fopen()</font>, percorre as contas com <font name='Courier'>getpwent()</font>, busca o grupo com <font name='Courier'>getgrgid()</font>, soma recursivamente <font name='Courier'>st.st_blocks / 2</font> no diretório pessoal (mesmo padrão <font name='Courier'>openat</font>/<font name='Courier'>fstatat</font> do <font name='Courier'>backup.c</font>, com cache para pastas repetidas), soma <font name='Courier'>VmRSS</font> por UID efetivo e imprime tudo via macro <font name='Courier'>LOG_INFO()</font>.", styles, width=W))

    story.append(Paragraph("4.1 Leitura de /proc e medição recursiva de disco (100% POSIX)", styles["SubHeading"]))
    story.append(Paragraph("- <b>Processos via /proc/&lt;pid&gt;/status</b>: <font name='Courier'>opendir(\"/proc\")</font> + <font name='Courier'>openat()</font> + <font name='Courier'>fdopen()</font> leem <font name='Courier'>Name:</font>, o 2o campo de <font name='Courier'>Uid:</font> (UID efetivo) e <font name='Courier'>VmRSS:</font> (KiB) de cada pasta numérica, armazenando num vetor dinâmico (<font name='Courier'>realloc</font> dobrando de 128 em diante).", styles["BulletItem"]))
    story.append(Paragraph("- <b>Disco via scan_dir() + cache</b>: usa <font name='Courier'>fstatat(..., AT_SYMLINK_NOFOLLOW)</font> e ignora outros filesystems (<font name='Courier'>st.st_dev != root_dev</font>), convertendo blocos de 512B (<font name='Courier'>st_blocks / 2</font>) em KiB. Pastas inacessíveis (<font name='Courier'>/root</font>) viram <font name='Courier'>unavailable</font>; pastas legíveis com subpasta bloqueada (<font name='Courier'>/run/systemd</font>) viram <font name='Courier'>KiB (partial)</font>; o cache <font name='Courier'>disk_cache</font> evita varrer <font name='Courier'>/bin</font> mais de uma vez.", styles["BulletItem"]))
    story.append(Paragraph("- <b>Log e modo -v</b>: usa <font name='Courier'>fopen(\"resources.log\", \"w\")</font> (permissão padrão <font name='Courier'>0644</font> via <font name='Courier'>umask</font>) e a macro <font name='Courier'>LOG_INFO(...)</font>, igual a <font name='Courier'>backup.c</font>, gravando no arquivo e no terminal simultaneamente sem ruído em <font name='Courier'>stderr</font>.", styles["BulletItem"]))

    # SECTION 5: Q&A
    story.append(CondPageBreak(6.5 * cm))
    story.append(Paragraph("5. Roteiro de Perguntas e Respostas para a Avaliação", styles["SectionHeading"]))
    qas = [
        ("P1 (Geral): O enunciado fala 'script', por que vocês implementaram tudo em C puro sem chamar comandos externos?",
         "Seguimos a proposta do repositório <font name='Courier'>systools</font> de implementar todas as ferramentas em C POSIX (<font name='Courier'>gnu99</font>), manipulando diretamente chamadas do kernel Linux (<font name='Courier'>renameat</font>, <font name='Courier'>openat</font>, <font name='Courier'>fstatat</font>, <font name='Courier'>read/write</font>) e <font name='Courier'>/proc</font>, sem depender de shell, <font name='Courier'>mv</font>, <font name='Courier'>cp</font>, <font name='Courier'>du</font> ou <font name='Courier'>ps</font>."),
        ("P2 (Alt. a vs Alt. d): Qual a diferença entre mover no organize.c e copiar no backup.c?",
         "No <font name='Courier'>organize.c</font>, <font name='Courier'>renameat()</font> apenas atualiza a referência de diretório para o mesmo inode no mesmo filesystem (O(1), sem copiar bytes). No <font name='Courier'>backup.c</font>, <font name='Courier'>cp()</font> cria um arquivo independente e copia blocos de 4 KiB com <font name='Courier'>read()</font> e <font name='Courier'>write()</font>."),
        ("P3 (Geral): Por que todos os arquivos usam funções terminadas em 'at' (openat, fstatat, mkdirat, renameat)?",
         "Operam diretamente a partir do descritor de diretório (<font name='Courier'>dirfd</font>) já aberto, dispensando concatenar caminhos com <font name='Courier'>snprintf</font> a cada entrada e evitando condições de corrida caso diretórios mudem durante a execução."),
        ("P4 (Alt. c): Como o organize -s ordena sem ficar copiando strings grandes?",
         "Ordena apenas um vetor de inteiros <font name='Courier'>indexes[]</font> com Bubble Sort (parada antecipada) e percorre os índices de trás para frente (<font name='Courier'>n_files - 1</font> até <font name='Courier'>0</font>) para exibir em ordem decrescente."),
        ("P5 (Alt. d e Alt. e): Por que usar AT_SYMLINK_NOFOLLOW no backup.c e no resources.c?",
         "Para não seguir links simbólicos durante a recursão de diretórios, prevenindo loops infinitos (ex.: link apontando para diretório pai) e duplicação indevida de dados ou blocos."),
        ("P6 (Alt. e): Como resources.c mede disco e RAM sem usar 'du' nem 'ps'?",
         "Para disco, <font name='Courier'>scan_dir()</font> percorre o diretório pessoal somando <font name='Courier'>st.st_blocks</font> (unidades de 512 bytes) no mesmo <font name='Courier'>st_dev</font> e divide por 2 para obter KiB. Para RAM e processos, lê <font name='Courier'>/proc/&lt;pid&gt;/status</font> extraindo <font name='Courier'>Name:</font>, o UID efetivo de <font name='Courier'>Uid:</font> e <font name='Courier'>VmRSS:</font>."),
        ("P7 (Alt. e): Como resources.c trata permissões negadas e diretórios compartilhados?",
         "Se a pasta pessoal não puder ser aberta (<font name='Courier'>/root</font>), registra <font name='Courier'>unavailable</font>. Se for legível mas tiver subpasta bloqueada (<font name='Courier'>/run/systemd</font>), marca <font name='Courier'>KiB (partial)</font>. O cache global <font name='Courier'>disk_cache</font> evita reescanear diretórios repetidos como <font name='Courier'>/bin</font>."),
    ]
    for q, a in qas:
        story.append(KeepTogether([Paragraph(q, styles["QATitle"]), Paragraph(a, styles["QABody"])]))

    # SECTION 6 & 7
    story.append(KeepTogether([
        Paragraph("6. Guia Prático de Demonstração ao Vivo (Linux / WSL)", styles["SectionHeading"]),
        make_code_box(
            "# 1. Compilar todos os binarios (organize, backup, resources)\n"
            "./build\n\n"
            "# 2. Demonstrar Alternativas (a), (b) e (c) de uma vez\n"
            "./test-organize -v -n -s\n\n"
            "# 3. Demonstrar Alternativa (d) criando backup com log e modo verboso\n"
            "./bin/backup -v -l dir1 dir2\n\n"
            "# 4. Demonstrar Alternativa (e) gerando resources.log e exibindo na tela\n"
            "./bin/resources -v",
            styles, width=W
        ),
    ]))

    story.append(KeepTogether([
        Paragraph("7. Cola Rápida de Chamadas de Sistema por Cabeçalho C", styles["SectionHeading"]),
        Table(
            [
                [Paragraph("<b>Cabeçalho</b>", styles["TableHeader"]), Paragraph("<b>Funções usadas</b>", styles["TableHeader"]), Paragraph("<b>Onde aparece e por quê</b>", styles["TableHeader"])],
                [Paragraph("<font name='Courier'>&lt;dirent.h&gt;</font>", styles["TableCell"]), Paragraph("<font name='Courier'>opendir, fdopendir, readdir, closedir, dirfd</font>", styles["TableCell"]), Paragraph("Todos: varredura de diretórios (<font name='Courier'>organize</font>, <font name='Courier'>backup</font>, <font name='Courier'>/proc</font> e homes em <font name='Courier'>resources</font>).", styles["TableCell"])],
                [Paragraph("<font name='Courier'>&lt;fcntl.h&gt;</font><br/><font name='Courier'>&lt;sys/stat.h&gt;</font>", styles["TableCell"]), Paragraph("<font name='Courier'>open, openat, stat, fstatat, mkdir, mkdirat</font>", styles["TableCell"]), Paragraph("Todos: inspeção de tipos/tamanhos (<font name='Courier'>S_ISDIR</font>, <font name='Courier'>st_size</font>, <font name='Courier'>st_blocks</font>, <font name='Courier'>st_dev</font>) e pastas.", styles["TableCell"])],
                [Paragraph("<font name='Courier'>&lt;stdio.h&gt;</font>", styles["TableCell"]), Paragraph("<font name='Courier'>renameat, fopen, fdopen, fgets, sscanf, fprintf</font>", styles["TableCell"]), Paragraph("<font name='Courier'>organize.c</font> (mover O(1)), <font name='Courier'>backup.c</font> (log) e <font name='Courier'>resources.c</font> (ler <font name='Courier'>/proc</font> e gravar log).", styles["TableCell"])],
                [Paragraph("<font name='Courier'>&lt;unistd.h&gt;</font><br/><font name='Courier'>&lt;getopt.h&gt;</font>", styles["TableCell"]), Paragraph("<font name='Courier'>read, write, close, getopt</font>", styles["TableCell"]), Paragraph("<font name='Courier'>backup.c</font> (cópia em blocos de 4 KiB) e parsing padronizado de CLI nos três utilitários.", styles["TableCell"])],
                [Paragraph("<font name='Courier'>&lt;pwd.h&gt;</font><br/><font name='Courier'>&lt;grp.h&gt;</font>", styles["TableCell"]), Paragraph("<font name='Courier'>setpwent, getpwent, endpwent, getgrgid</font>", styles["TableCell"]), Paragraph("<font name='Courier'>resources.c</font>: enumeração das contas do sistema e consulta do grupo principal.", styles["TableCell"])],
                [Paragraph("<font name='Courier'>&lt;time.h&gt;</font><br/><font name='Courier'>&lt;stdlib.h&gt;</font>", styles["TableCell"]), Paragraph("<font name='Courier'>time, localtime, strftime, calloc, realloc, free</font>", styles["TableCell"]), Paragraph("<font name='Courier'>backup.c</font> (timestamp do log), <font name='Courier'>organize.c</font> e <font name='Courier'>resources.c</font> (alocação dinâmica).", styles["TableCell"])],
            ],
            colWidths=[3.0 * cm, 5.2 * cm, 8.8 * cm],
            style=TableStyle([("BACKGROUND", (0, 0), (-1, 0), NAVY), ("GRID", (0, 0), (-1, -1), 0.5, BORDER_GRAY), ("ROWBACKGROUNDS", (0, 1), (-1, -1), [colors.white, BG_LIGHT]), ("VALIGN", (0, 0), (-1, -1), "TOP"), ("TOPPADDING", (0, 0), (-1, -1), 4.2), ("BOTTOMPADDING", (0, 0), (-1, -1), 4.2), ("LEFTPADDING", (0, 0), (-1, -1), 6), ("RIGHTPADDING", (0, 0), (-1, -1), 6)]),
        ),
    ]))

    hf = make_header_footer("systools - Documentação Completa das Alternativas (a), (b), (c), (d) e (e)", "Guia de Apresentação", 2.0)
    doc.build(story, onFirstPage=hf, onLaterPages=hf)


def render_pdf(pdf_path, out_dir, prefix):
    os.makedirs(out_dir, exist_ok=True)
    doc = fitz.open(pdf_path)
    for i, page in enumerate(doc):
        pix = page.get_pixmap(dpi=150)
        pix.save(os.path.join(out_dir, f"{prefix}_{i + 1}.png"))
    print(f"{pdf_path}: {len(doc)} pages rendered with prefix '{prefix}'")


if __name__ == "__main__":
    org_n = count_lines("organize.c")
    bak_n = count_lines("backup.c")
    res_n = count_lines("resources.c")
    print(f"Line counts: organize.c={org_n}, backup.c={bak_n}, resources.c={res_n}")
    p1 = "output/pdf/relatorio-documentacao-resources.pdf"
    p2 = "output/pdf/relatorio-completo-todas-alternativas.pdf"
    build_resources_pdf(p1, res_n)
    build_all_alternatives_pdf(p2, org_n, bak_n, res_n)
    render_pdf(p1, "tmp/pdfs", "res")
    render_pdf(p2, "tmp/pdfs", "all")
