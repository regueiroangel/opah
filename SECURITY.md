# Security

## Reporting a problem

Please report it **privately**, through *Security › Report a vulnerability* of the
[repository](https://github.com/regueiroangel/opah/security/advisories/new), not in a public issue. Say what an attacker can do, with which
version, and how to repeat it; a file that shows it helps.

Opah is the work of one person in spare time. You will get an answer, a fix as soon as there is one, and credit if you want it, but no promise of
a date.

Only the newest version gets fixes.

## What counts

A file manager opens what strangers made. These are problems, for example:

- An archive, a name or a link that makes Opah write, replace or delete something outside the folder it was told to use.
- A file whose preview, thumbnail or conversion runs code or a command.
- A server that reaches files on your machine through SFTP.
- A password that ends up in a list of processes, a log or a file.

Files are also opened by other programs (`ffmpeg`, poppler, LibreOffice, ImageMagick). A hole in one of those belongs to its own project, but
tell us if Opah calls it in a way that makes it worse. Problems that need someone who already runs programs as you are out of scope.
