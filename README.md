# *`woody_woodpacker`*
`42 cursus compliant`

https://www.reverseengineering.app/en/techniques/elf-packing :
```
A packed ELF stores the real program compressed or encrypted inside a small loader.
When the file is executed, the loader's stub rebuilds the original segments in memory and jumps to them,
so strings, a disassembler and most static signatures see only the stub and a block of high-entropy data.
...
```

<img width="1287" height="1413" alt="Screenshot from 2026-12-08 17-20-25" src="https://github.com/user-attachments/assets/18fb9413-c3fc-4887-94e1-c6c8bbf84284" />

