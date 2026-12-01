import os
import re

for i in range(1, 11):
    filename = f"input{i}.txt"

    with open(filename, "r", encoding="utf-8") as f:
        content = f.read()

    # 删除所有空白字符
    content = re.sub(r"\s+", "", content)

    with open(filename, "w", encoding="utf-8") as f:
        f.write(content)

    print(f"已处理：{filename}")