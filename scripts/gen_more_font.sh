#!/usr/bin/env bash
# AI Passport Muse voice (unofficial). Licensed under the Apache License, Version 2.0; see LICENSE.
# Writes component/muse_font_tc_more_16.c again: 500 hanzi the SDK's Traditional Chinese font lacks (place names, given
# names, food and everyday talk in Taiwan), bopomofo's tone marks and the geta mark. Only for changing which: the file is
# here already. Needs curl, shasum, python3 and npx. From the SDK's tools/muse/gen_cjk_noto_tc_font.sh.
set -euo pipefail
OUT="$(cd "$(dirname "$0")/.." && pwd)/component/muse_font_tc_more_16.c"
T="$(mktemp -d)"
trap 'rm -rf "$T"' EXIT
curl -fsSL -o "$T/noto.otf" "https://github.com/notofonts/noto-cjk/raw/f8d157532fbfaeda587e826d4cd5b21a49186f7c/Sans/SubsetOTF/TC/NotoSansTC-Medium.otf"
echo "bf206dca0975779bac71cb49a037a364156ca98a0c431b1b7d6b29fb8952ac7e  $T/noto.otf" | shasum -a 256 -c - > /dev/null
HANZI="$(python3 - <<'EOF'
cps = {ord(c) for c in """
亹仝伎佘佶佼侄侗倜倢偈偟偲傣儆儹凃剉劭叡呤咂咔咭哆哏哐哧哳唭唲啥啵啷喆喑喨喵嗒嗔嗝嗲嘌噁噌噔噘嚓囍囔
囟囡囧囹圜圮坯坳坵垵埕埵堀堃堙墉墘夯妗妘妡姝姵娸婕婧媗嬅嬛孢孥宕宬屄屌屣岬峋崽嵋嶂嶙嶷帔帙幄庄庋廒彖
彘彣彧徭徯徼忉忐忑忡忤忮忻怙怦恁恚悒悝悱愫慓憋憍憨懟戥戽扞扦拊拏挎挲挹捅捋捭掂掇掐掮掰揄揎揠揶搐搢搥
摀摳撂擤斌斝斲旃旻旼昵暌暐杈杌枒枵枷柜栱栲栳桉桎梏棱棼椪椹椽椿楂楬槤槿樨橛檎欑欷欸歃歔歛殄毘氆氰汩沏
沓洄洳浠浣涂淀淖淼湳溟溤溽漉潢瀅瀣瀧灝炔炘炷烷焗焢煒煲煸熏熗熠燁燹燿爌狒狻猊猝猢獠玎玹珈珣珥珺琇琤琬
琮瑀瑄瑋瑗璇璐瓞甯町畇畛疔痀痧痹痼瘝瘼皙眈眯睚瞅矲砒砦硅硐碇碴礡祂祛祜秕稗穸窀窣窳窸竤竦笈笏笥笱笳筊
筌筘筱箍箜箬篝簋粄粑粘粲粼粿糅糌糍糗糬紘繇纛罅罣羧翊翦翾肽胙胺脢腊腩臊舴舺艟艨芃芊芎芡芫芮苡苳苻苾茛
茜茬茭茯茼荳荽莙莛莨莩莿菇菎菖菡菪萏萣葚葳葶葺蒟蒡蒴蒺蒻蓁蓍蓖蓼蔻蕤薏薙藜蘅蘹蘼蚋蚍蚧蛸蜉蜍蜒蜚蜮蝣
蝤蝪螅螈螗螯螵螽蟥蟳蠊衩衲衿袪裎裱褙襁觚觥觫觳誒豇貅貔跫踉踮踽蹩蹭迻逋逑逡逭遒邯郫郴鄔酐酖酚酡酢酮酯
酶醍醐醚醛醪醭醯釷鈦鈺鎧鑌鑫閰阨陟雎霈靚靳餑餜餺饃饔馗馝馞騏驊骶鬈鬘鬟鬻魠鮟鯓鯤鰹鱇鱈鵔鸃麌黐黥黮黹
""" if not c.isspace()}
assert len(cps) == 500, len(cps)
print(",".join(hex(c) for c in sorted(cps)))
EOF
)"
npx -y lv_font_conv@1.5.3 --font "$T/noto.otf" --size 16 --bpp 4 --format lvgl --lv-font-name muse_font_tc_more_16 \
    --no-compress -r 0x2C7,0x2C9-0x2CB,0x2D9,0x3013 -r "$HANZI" -o "$T/font.c"
python3 - "$T/font.c" "$OUT" <<'EOF'
import re
import sys
new, out = sys.argv[1:]
text = open(new, encoding="utf-8").read()
text = re.sub(r'#ifdef LV_LVGL_H_INCLUDE_SIMPLE\n.*?#endif', '#include "lvgl.h"', text, count=1, flags=re.S)
text = re.sub(r"^ \* Opts:.*$", " * Opts: --size 16 --bpp 4 --no-compress, and the characters of scripts/gen_more_font.sh", text,
              count=1, flags=re.M)
notice = open(out, encoding="utf-8").read().split("*/\n\n", 1)[0] + "*/\n\n"
open(out, "w", encoding="utf-8").write(notice + text)
EOF
echo "wrote $OUT"
