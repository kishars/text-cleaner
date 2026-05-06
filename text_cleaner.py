import tkinter as tk
from tkinter import ttk, scrolledtext, messagebox
import re

# 提示词字数限制
LIMITS = {
    "可灵": 500,
    "Seedance 2": 300,
    "HappyHorse": 200,
}

def clean_text(text):
    # 去除Markdown标题 ## ### 等
    text = re.sub(r'#{1,6}\s*', '', text)
    # 去除Markdown粗体/斜体 **text** *text* __text__ _text_
    text = re.sub(r'\*{1,3}([^*]+)\*{1,3}', r'\1', text)
    text = re.sub(r'_{1,3}([^_]+)_{1,3}', r'\1', text)
    # 去除Markdown代码块 ```code```
    text = re.sub(r'```[\s\S]*?```', '', text)
    text = re.sub(r'`([^`]+)`', r'\1', text)
    # 去除Markdown链接 [text](url)
    text = re.sub(r'\[([^\]]+)\]\([^\)]+\)', r'\1', text)
    # 去除Markdown图片 ![alt](url)
    text = re.sub(r'!\[[^\]]*\]\([^\)]+\)', '', text)
    # 去除Markdown列表符号 - * +
    text = re.sub(r'^\s*[-*+]\s+', '', text, flags=re.MULTILINE)
    # 去除数字列表 1. 2. 等
    text = re.sub(r'^\s*\d+\.\s+', '', text, flags=re.MULTILINE)
    # 去除Markdown引用 >
    text = re.sub(r'^\s*>\s*', '', text, flags=re.MULTILINE)
    # 去除Markdown分割线 --- *** ___
    text = re.sub(r'^[-*_]{3,}\s*$', '', text, flags=re.MULTILINE)
    # 去除HTML标签
    text = re.sub(r'<[^>]+>', '', text)
    # 去除所有空格（包括中英文空格、tab、全角空格）
    text = re.sub(r'[\s　\t]+', '', text)
    # 去除多余换行
    text = re.sub(r'\n+', '', text)
    return text.strip()

def process_text():
    input_text = input_box.get("1.0", tk.END)
    cleaned = clean_text(input_text)
    output_box.config(state='normal')
    output_box.delete("1.0", tk.END)
    output_box.insert("1.0", cleaned)
    output_box.config(state='disabled')
    update_count(cleaned)

def update_count(text=None):
    if text is None:
        text = output_box.get("1.0", tk.END).strip()
    count = len(text)
    count_label.config(text=f"当前字数：{count}")
    # 更新进度条
    for name, limit in LIMITS.items():
        pct = min(count / limit, 1.0)
        bars[name]['bar']['value'] = pct * 100
        bars[name]['label'].config(text=f"{count}/{limit}")
        if count > limit:
            bars[name]['bar'].configure(style='Red.Horizontal.TProgressbar')
        else:
            bars[name]['bar'].configure(style='Green.Horizontal.TProgressbar')

def copy_output():
    result = output_box.get("1.0", tk.END).strip()
    root.clipboard_clear()
    root.clipboard_append(result)
    messagebox.showinfo("复制成功", "已复制到剪贴板！")

def clear_all():
    input_box.delete("1.0", tk.END)
    output_box.config(state='normal')
    output_box.delete("1.0", tk.END)
    output_box.config(state='disabled')
    count_label.config(text="当前字数：0")
    for name in LIMITS:
        bars[name]['bar']['value'] = 0
        bars[name]['label'].config(text=f"0/{LIMITS[name]}")

# ========== UI ==========
root = tk.Tk()
root.title("提示词文本清理工具")
root.geometry("820x680")
root.resizable(True, True)
root.configure(bg="#1e1e2e")

FONT_TITLE = ("微软雅黑", 15, "bold")
FONT_LABEL = ("微软雅黑", 10)
FONT_SMALL = ("微软雅黑", 8)
BG = "#1e1e2e"
FG = "#cdd6f4"
BTN_BG = "#313244"
BTN_FG = "#cdd6f4"
ACCENT = "#89b4fa"
BOX_BG = "#181825"

title_lbl = tk.Label(root, text="✦ 提示词文本清理工具 ✦", font=FONT_TITLE, bg=BG, fg=ACCENT)
title_lbl.pack(pady=(16, 4))

frame_main = tk.Frame(root, bg=BG)
frame_main.pack(fill='both', expand=True, padx=18, pady=6)

# 输入
tk.Label(frame_main, text="输入文本（支持Markdown/带空格文本）", font=FONT_LABEL, bg=BG, fg=FG).pack(anchor='w')
input_box = scrolledtext.ScrolledText(frame_main, height=10, font=("Consolas", 10),
    bg=BOX_BG, fg=FG, insertbackground=FG, relief='flat', borderwidth=2)
input_box.pack(fill='both', expand=True, pady=(2, 6))

# 按钮行
btn_frame = tk.Frame(frame_main, bg=BG)
btn_frame.pack(pady=4)
btn_style = dict(font=("微软雅黑", 10, "bold"), bg=BTN_BG, fg=BTN_FG,
    activebackground=ACCENT, activeforeground="#1e1e2e", relief='flat',
    padx=18, pady=6, cursor='hand2', bd=0)

tk.Button(btn_frame, text="🧹 一键清理", command=process_text, **btn_style).pack(side='left', padx=8)
tk.Button(btn_frame, text="📋 复制结果", command=copy_output, **btn_style).pack(side='left', padx=8)
tk.Button(btn_frame, text="🗑 清空", command=clear_all, **btn_style).pack(side='left', padx=8)

# 输出
tk.Label(frame_main, text="清理后文本", font=FONT_LABEL, bg=BG, fg=FG).pack(anchor='w')
output_box = scrolledtext.ScrolledText(frame_main, height=8, font=("Consolas", 10),
    bg=BOX_BG, fg="#a6e3a1", insertbackground=FG, relief='flat', borderwidth=2, state='disabled')
output_box.pack(fill='both', expand=True, pady=(2, 6))

# 字数
count_label = tk.Label(frame_main, text="当前字数：0", font=FONT_LABEL, bg=BG, fg=ACCENT)
count_label.pack(anchor='w', pady=(2, 6))

# 字数限制进度条
style = ttk.Style()
style.theme_use('clam')
style.configure('Green.Horizontal.TProgressbar', troughcolor=BOX_BG, background='#a6e3a1', thickness=14)
style.configure('Red.Horizontal.TProgressbar', troughcolor=BOX_BG, background='#f38ba8', thickness=14)

bars = {}
limit_frame = tk.Frame(frame_main, bg=BG)
limit_frame.pack(fill='x', pady=4)
for name, limit in LIMITS.items():
    row = tk.Frame(limit_frame, bg=BG)
    row.pack(fill='x', pady=3)
    tk.Label(row, text=f"{name}（上限 {limit} 字）", font=FONT_LABEL, bg=BG, fg=FG, width=22, anchor='w').pack(side='left')
    bar = ttk.Progressbar(row, length=380, mode='determinate', style='Green.Horizontal.TProgressbar')
    bar.pack(side='left', padx=8)
    lbl = tk.Label(row, text=f"0/{limit}", font=FONT_LABEL, bg=BG, fg=FG, width=10)
    lbl.pack(side='left')
    bars[name] = {'bar': bar, 'label': lbl}

# 版权
copy_lbl = tk.Label(root, text="copyright@kishars 2026-2030", font=FONT_SMALL, bg=BG, fg="#585b70")
copy_lbl.pack(side='bottom', pady=(2, 8))

root.mainloop()
