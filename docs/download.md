---
layout: default
title: Download My Video Downloader
description: Get the latest MSI, DMG, DEB, RPM, AppImage or Flatpak build for Windows, macOS and Linux.
---

<h1>Download</h1>
<p class="lead">Latest stable release, from GitHub Releases.</p>

<div class="cta-row">
  <a class="btn" href="https://github.com/hassanxs/my-video-downloader/releases/latest">Latest release</a>
</div>

<h2>Packages</h2>
<table>
  <thead><tr><th>Platform</th><th>Package</th><th>Notes</th></tr></thead>
  <tbody>
    <tr><td>Windows 10/11 (x64)</td><td><code>.msi</code>, <code>.zip</code></td>
        <td>MSI installs per-user; ZIP is portable. Code-signed when the maintainer publishes a signed build.</td></tr>
    <tr><td>macOS 12+ (arm64/Intel)</td><td><code>.dmg</code>, <code>.tar.gz</code></td>
        <td>Signed and notarized when the maintainer publishes a signed build.</td></tr>
    <tr><td>Debian / Ubuntu</td><td><code>.deb</code></td>
        <td>Built on Ubuntu LTS; Qt 6.8 and FFmpeg are dependencies.</td></tr>
    <tr><td>Fedora / openSUSE</td><td><code>.rpm</code></td>
        <td>Qt 6.8 and FFmpeg are dependencies.</td></tr>
    <tr><td>Arch Linux</td><td><code>PKGBUILD</code></td>
        <td>Build with <code>makepkg -si</code>; see <code>packaging/linux/PKGBUILD</code>.</td></tr>
    <tr><td>Any Linux (x86_64)</td><td><code>.AppImage</code></td>
        <td>Bundles the Qt runtime; no installation needed.</td></tr>
    <tr><td>Flathub</td><td>Flatpak</td>
        <td>Manifest at <code>packaging/linux/flatpak/</code>; published to Flathub separately.</td></tr>
  </tbody>
</table>

<h2>Requirements</h2>
<ul>
  <li><strong>Windows:</strong> 64-bit Windows 10 or later.</li>
  <li><strong>macOS:</strong> macOS 12 (Monterey) or later.</li>
  <li><strong>Linux:</strong> glibc 2.35+, Qt 6.8 runtime, FFmpeg on PATH for HLS/DASH.</li>
</ul>

<h2>Build from source</h2>
<pre><code>git clone https://github.com/hassanxs/my-video-downloader.git
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build --prefix install</code></pre>
<p>See the <a href="https://github.com/hassanxs/my-video-downloader#readme">README</a>
and <a href="https://github.com/hassanxs/my-video-downloader/blob/main/packaging/README.md">packaging notes</a>
for platform-specific details.</p>
