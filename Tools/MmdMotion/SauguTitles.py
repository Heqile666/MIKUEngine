"""On-picture titles for the Cinderella / SAUGU / 黎雨沫曦 cut, 60 Hz."""
from pathlib import Path
import os

GOLD = '0xF6C899'
IVORY = '0xFFF5E8'
SILVER = '0xD6DEED'
SONG = 'FREELY TOMORROW'
ARTIST = 'Mitchie M feat. 初音ミク'
SANS = 'msyh.ttc'
SERIF = 'constan.ttf'
CAPS = 'GOTHIC.TTF'
CREDIT_SIZE = 31


def text(line, x, y, size, color, start, end=None, font=SANS, fade=.85, scale=1):
    fonts = Path(os.environ.get('WINDIR', 'C:/Windows')) / 'Fonts'
    path = (fonts / font).as_posix().replace(':', r'\:')
    # The credits stay legible through the last moving frame.
    alpha = f"clip((t-{start})/{fade},0,1)"
    enabled = f"gte(t,{start})"
    if end is not None:
        alpha += f"*clip(({end}-t)/{fade},0,1)"
        enabled = f"between(t,{start},{end})"
    return (f"drawtext=fontfile='{path}':text='{line}':expansion=none:"
            f"fontsize={size*scale}:fontcolor={color}:shadowcolor=black@0.56:shadowy={2*scale}:"
            f"borderw={scale if size == CREDIT_SIZE else 0}:bordercolor=black@0.55:"
            f"x={x*scale}-tw/2:y='{y*scale}+{8*scale}*clip(1-(t-{start})/{fade},0,1)':"
            f"alpha='{alpha}':enable='{enabled}'")


def opening(scale=1):
    # The subject's crown enters the centre of the frame at the first cut, F202.
    return ','.join((
        text('C I N D E R E L L A', 960, 94, 29, GOLD, .10, 3.18, CAPS, .52, scale),
        text(SONG, 960, 156, 96, IVORY, .21, 3.32, SERIF, .58, scale),
        text('Mitchie M    ×    初音ミク', 960, 287, 32, SILVER, .42, 3.18, fade=.52, scale=scale),
    ))


def closing(start, scale=1):
    # One type size throughout. Roles and contributors differ in colour only.
    # Reserve a second line on both sides for the two long attributions.
    size = CREDIT_SIZE
    rows = (158, 278, 398, 518, 686, 806, 926)
    lines = []
    for x, title, groups in (
        (335, 'M U S I C    /    M O T I O N', (
            ('作词 · 作曲 · 编曲', 'Mitchie M'),
            ('共作词', 'ЯIRE'),
            ('演唱', '初音ミク'),
            ('编舞', 'SEGA feat. HATSUNE MIKU Project', 'Marza Animation Planet / 危機'),
            ('动作', 'SAUGU, 危機'),
            ('动作表演', '危機'),
            ('动作重定向 · 表情 · 口型', 'SAUGU'),
        )),
        (1585, 'C A M E R A    /    S T A G E', (
            ('镜头', 'SAUGU0311'),
            ('镜头制作', '黎雨沫曦'),
            ('角色模型', '《白银之城》灰姑娘'),
            ('动作转换参考骨架', 'おやぶん式初音ミク Ver.1.23d', 'おやぶん'),
            ('舞台', '《白银之城》夜景沙滩'),
            ('麦克风', 'MIKUEngine 项目道具'),
            ('骨骼绑定 · 物理模拟 · 渲染', 'Blender    /    MIKUEngine'),
        )),
    ):
        lines.append(text(title, x, 65, size, GOLD, start, scale=scale))
        for i, (role, *names) in enumerate(groups):
            at = start + .04 + i*.026
            lines.append(text(role, x, rows[i], size, GOLD, at, scale=scale))
            for j, name in enumerate(names, 1):
                lines.append(text(name, x, rows[i]+46*j, size, IVORY, at+.025, scale=scale))
    return ','.join(lines)


def notes(source):
    credit = (source/'VideoCredits_SAUGU_LiYuMoXi.txt').read_text(encoding='utf-8-sig').strip()
    return (f'《{SONG}》\n作词、作曲、编曲　Mitchie M\n共作词　ЯIRE\n演唱　初音ミク\n'
            'https://www.nicovideo.jp/watch/sm15172108\n'
            '音乐使用说明　https://ssl.form-mailer.jp/fms/f58084e3215162\n\n'
            + credit + '\n口型　SAUGU 动作数据\n'
            '编舞　SEGA feat. HATSUNE MIKU Project、Marza Animation Planet、危機（kino）\n'
            'https://www.youtube.com/watch?v=S9jEbToY4hU\n'
            '动作转换参考骨架　おやぶん式初音ミク Ver.1.23d／おやぶん\n\n'
            '角色模型　《白银之城》灰姑娘（Cinderella）\n舞台　《白银之城》夜景沙滩\n'
            '麦克风　MIKUEngine 项目道具（Microphone.blend），材质使用《白银之城》高光贴图\n'
            '骨骼绑定　Blender\n动画适配、物理模拟及渲染　MIKUEngine\n'
            '剪辑、字幕与编码　FFmpeg\n'
            '角色、场景和美术资源权利归各自权利人所有。\n')
