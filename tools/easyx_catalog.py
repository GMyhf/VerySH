"""Generate offline script API docs and audit coverage against the pinned SDK."""
import argparse
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
ENTRY = re.compile(r'^X\((\w+),"([bBcCiIdDsS]+)",.*,("(?:[^"\\]|\\.)*"),("(?:[^"\\]|\\.)*")\)$')
TYPE = {'b':'Bool', 'c':'Char', 'i':'Int', 'd':'Double', 's':'String'}


def entries():
    result=[]
    for line in (ROOT/'lib/teasyx/bindings.inc').read_text(encoding='ascii').splitlines():
        if not line.startswith('X('):
            continue
        match=ENTRY.match(line)
        if not match:
            raise ValueError(f'Cannot read binding metadata: {line}')
        name,signature,doc,owner=match.groups()
        implementation=line[match.end(2)+2:match.start(3)-1]
        access={'I':'i','D':'d','DR':'d','S':'s','C':'c','B':'b'}
        for macro,index in re.findall(r'\b(I|D|DR|S|C|B)\((\d+)\)',implementation):
            index=int(index)
            if index>=len(signature)-1 or signature[index+1].lower()!=access[macro]:
                raise ValueError(f'{name}: ABI parameter {index} does not match {macro} access')
            if macro=='DR' and signature[index+1]!='D':
                raise ValueError(f'{name}: output Double must be a reference parameter')
        result.append({'name':name,'signature':signature,'documentation':json.loads(doc),'official':json.loads(owner)})
    return result


def official_functions():
    names=set()
    for filename in ('easyx.h','graphics.h'):
        text=(ROOT/'third_party/easyx/include'/filename).read_text(encoding='utf8')
        text=re.sub(r'/\*.*?\*/|//[^\n]*','',text,flags=re.S)
        depth=0
        for line in text.splitlines():
            if depth==0 and not line.lstrip().startswith('#'):
                match=re.search(r'\b(?:void|int|bool|HWND|HDC|COLORREF|DWORD\s*\*|IMAGE\s*\*|ExMessage|MOUSEMSG|TCHAR\s*\*)\s*(\w+)\s*\(',line)
                if match:
                    names.add(match.group(1))
            depth+=line.count('{')-line.count('}')
    return names


def render(items):
    lines=['# EasyX 脚本接口','',
           '后端为官方 EasyX 26.9.25，使用项目本地下载的 TDM-GCC 4.9.2 x86 静态库。',
           '原有 `initg`、`closeg`、`colorpoint`、`clearcolor`、`clearg`、`makergbcolor` 六个名称继续可用。','',
           '语言仍使用 Bool、Char、Int、Double、String。IMAGE、POINT 列表、RECT、LOGFONT、LINESTYLE、FILLSTYLE、ExMessage、MOUSEMSG、HRGN 和缓冲区通过 Int 句柄操作。',
           '句柄由 teasyx 拥有，用 ReleaseObject 显式释放；closegraph、closeg 或 DLL 卸载会在关闭 SDK 上下文前释放所有剩余对象，并使这些句柄失效。',
           '0 在图像参数中表示屏幕；有些要求实际 IMAGE 的函数不接受 0。缓冲区会保留对应 IMAGE；屏幕缓冲区在窗口关闭或重新初始化后失效。',
           '快照对象修改后需调用对应 setter 生效。消息字段只应按 message 类型读取。GetHWnd/GetImageHDC 返回借用的 Win32 句柄，不属于受管理对象，不能传给 ReleaseObject。','',
           'C++ 的默认参数和重载通过基本名称与 `_ex`、`_full`、`_object` 等明确名称提供，参数数量固定；下表列出实际签名。',
           '原生 void 函数的 Bool 返回值按原插件约定为 False，应忽略；旧六个函数保留原有结果约定。下表示例假定已加载 console 和 teasyx，并初始化绘图设备。',
           '颜色参数使用 Windows COLORREF（0x00BBGGRR）；GetImageBuffer 的原始 DWORD 像素为 0x00RRGGBB。',
           '函数、参数说明和原生类型也可以离线查询：`vwtcc --help teasyx circle` 或 `Do Call Help ( & "circle" )`。','',
           '## 示例','', '```text','Prefix','Do Call Load ( & "teasyx" )','Do Call initg ( 320 240 )','Do Call setfillcolor ( Call RGB ( 255 0 0 ) )','Do Call solidcircle ( 160 120 40 )','Do Call saveimage ( & "circle.png" 0 )','Do Call closeg ()','Exit','```','',
           '## 类型与字段','',
           '- RECT：left、top、right、bottom。','- LINESTYLE：style、thickness、count（只读）；LineStyleBuffer/LineStyleSetPattern 读写自定义线型。',
           '- FILLSTYLE：style、hatch；FillStyleImage 返回图案 IMAGE 的副本。',
           '- LOGFONT：height、width、escapement、orientation、weight、italic、underline、strikeout、charset、outprecision、clipprecision、quality、pitchandfamily；GetFontFace/SetFontFace 管理字体名。',
           '- ExMessage：message、x、y、wheel、ctrl、shift、lbutton、mbutton、rbutton、vkcode、scancode、extended、prevdown、ch、wParam、lParam。',
           '- MOUSEMSG：message、x、y、wheel、ctrl、shift、lbutton、mbutton、rbutton。',
           '- CreatePoints/SetPoint 管理 POINT 列表；CreateBuffer/BufferGet/BufferSet 管理 DWORD 数组。',
           '- SDK 的颜色、线型、填充、消息、光栅操作等常量在 Load 后注册。形如 CROSS_FILL 的旧复合填充宏通过 LegacyFillStyle("CROSS_FILL") 设置。','',
           '## 接口清单','', '| 脚本函数 | 参数类型 → 返回类型 | 说明 |','|---|---|---|']
    for entry in items:
        sig=entry['signature']
        args=', '.join(TYPE[c.lower()]+('&' if c.isupper() else '') for c in sig[1:]) or '无'
        desc=entry['documentation'].replace('|','\\|')
        lines.append(f'| `{entry["name"]}` | {args} → {TYPE[sig[0].lower()]} | {desc} |')
    lines+=['','## 来源与覆盖','',
            '通过官方 SDK 的两个头文件提取全局函数名，并与本表的原生函数映射核对；缺失映射会使校验失败。',
            '这项检查证明接口名覆盖及全部包装的编译/链接，不等于所有交互式参数组合均已运行测试。实际运行覆盖见测试记录。',
            '官方资料：[参考手册](https://docs.easyx.cn/zh-cn/intro)、[手动安装与工具链](https://docs.easyx.cn/zh-cn/manual-setup)、[版权声明](https://easyx.cn/copyright)。',
            'SDK 下载 URL、归档和各文件 SHA-256 保存在本地 `third_party/easyx/provenance.json`，由 `tools/fetch_easyx.py` 固定版本校验。','']
    return '\n'.join(lines)


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--check',action='store_true')
    args=parser.parse_args()
    items=entries()
    names=[e['name'] for e in items]
    assert len(names)==len(set(names)), 'Duplicate script function name'
    official=official_functions()
    missing=official-{e['official'] for e in items}
    if missing:
        raise SystemExit(f'Missing official EasyX APIs: {sorted(missing)}')
    result=render(items)
    path=ROOT/'docs/EASYX.md'
    if args.check:
        assert path.read_text(encoding='utf8')==result, 'Run python tools/easyx_catalog.py to refresh docs'
    else:
        path.parent.mkdir(exist_ok=True)
        path.write_text(result,encoding='utf8')
    print(f'{len(items)} bindings; {len(official)} official global API names covered; docs verified.')


if __name__=='__main__':
    main()
