---
layout: default
title: User guide — My Video Downloader
description: How to download, convert, subscribe and configure My Video Downloader.
---

<h1>User guide</h1>

<h2>Download a video</h2>
<ol>
  <li>Click <strong>Paste Link</strong> (or press the toolbar button) and paste a URL.</li>
  <li>The app resolves the page: for YouTube it uses the InnerTube API, for other
      sites it uses per-service parsers or public oEmbed metadata.</li>
  <li>The item appears in the media list with progress, speed and state.</li>
</ol>

<h2>Smart Mode</h2>
<p>Enable <em>Smart Mode</em> in the toolbar. When it is on, supported links are
detected from the clipboard and the built-in browser shows a
<strong>Download This Page</strong> button when you are on a supported page.</p>

<h2>Subscriptions</h2>
<ol>
  <li>Open the <em>Subscriptions</em> tab in the media list.</li>
  <li>Click <strong>Add Subscription</strong> and paste a YouTube channel or
      playlist URL (you can also use the <strong>Subscribe</strong> button in the
      browser).</li>
  <li>Enable <em>Auto-download</em> to queue new videos automatically.</li>
  <li>Use <strong>Check Now</strong> / <strong>Check All</strong> to refresh
      immediately; automatic checks run every 30 minutes by default.</li>
</ol>
<div class="note">Channel scanning currently supports YouTube's public feed.
Other services can be stored as subscriptions but cannot be checked yet.</div>

<h2>Convert, remux and subtitles</h2>
<ul>
  <li>Right-click an item → <strong>Convert…</strong> to choose MP4/MKV (fast remux),
      WebM (transcode) or M4A (audio extract).</li>
  <li><strong>Save Subtitles</strong> downloads the caption track and embeds it into
      the file.</li>
  <li>HLS/DASH and adaptive streams are handled by FFmpeg automatically. Set its
      path under Preferences → Advanced if it is not on your PATH.</li>
</ul>

<h2>Preferences</h2>
<ul>
  <li><strong>General</strong> — language, appearance (system/light/dark), Smart Mode,
      background/startup behaviour, download folder.</li>
  <li><strong>Advanced</strong> — parallel downloads, FFmpeg path, storage shortcuts.</li>
  <li><strong>Connection</strong> — HTTP/SOCKS5 proxy settings applied to all requests.</li>
  <li><strong>Notification</strong> — show/hide toast notifications and sounds.</li>
  <li><strong>Authorization</strong> — informational only; this build has no cloud
      account features.</li>
</ul>

<h2>Daily limits</h2>
<p>The control panel can enforce a client-side daily limit: a maximum number of
items per day and/or a total size. Limits are local, reset each day, and can be
reset manually. There is no server-side quota or licence gate.</p>

<h2>Keyboard and mouse</h2>
<ul>
  <li>Single click selects an item; the details pane shows metadata and actions.</li>
  <li>Double-click opens the downloaded file.</li>
  <li>Right-click opens the context menu.</li>
</ul>
