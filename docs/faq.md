---
layout: default
title: FAQ — My Video Downloader
description: Frequently asked questions about the clean-room video downloader.
---

<h1>FAQ</h1>

<h3>Is this affiliated with 4K Video Downloader+?</h3>
<p>No. My Video Downloader is an independent, MIT-licensed clean-room project.
No proprietary source code or assets are used.</p>

<h3>Does it include a licence / activation system?</h3>
<p>No. There is no licence activation, feature unlocking or cloud account. Every
feature in this build works without signing in or paying.</p>

<h3>Why do I need FFmpeg?</h3>
<p>HLS/DASH streams and adaptive video+audio pairs are assembled with FFmpeg.
Place <code>ffmpeg</code> on your PATH or set its location in
Preferences → Advanced. Direct progressive downloads do not need it.</p>

<h3>Why did a download fail on site X?</h3>
<p>Many sites change their player APIs or block automated requests. Only the
services marked implemented have reliable parsers; stub services are recognised
but cannot be downloaded yet. Some failures may require a signature solver that
is still pending.</p>

<h3>What do subscriptions do?</h3>
<p>They store a channel/playlist URL and periodically check for new videos. For
YouTube the public channel feed is used. Auto-download queues new items;
otherwise you get a notification.</p>

<h3>What are the daily limits?</h3>
<p>Optional, client-side caps you configure yourself (items per day and/or total
size). They reset each day. There is no server-side quota.</p>

<h3>Does the app phone home?</h3>
<p>No analytics or telemetry. The only outbound requests are the ones needed to
resolve/download the media you ask for, plus optional update checks.</p>

<h3>Where can I report a bug or request a parser?</h3>
<p>Use the
<a href="https://github.com/hassanxs/my-video-downloader/issues">issue tracker</a>.
Choose “parser request” when asking for a new service.</p>
