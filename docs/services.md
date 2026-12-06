---
layout: default
title: Supported services — My Video Downloader
description: Status of each supported service/parser in My Video Downloader.
---

<h1>Supported services</h1>
<p class="lead">
  The product targets 24 services. Parsers are clean-room implementations; some
  sites may block automated access and need follow-up work.
</p>

<table>
  <thead><tr><th>Service</th><th>Status</th><th>Notes</th></tr></thead>
  <tbody>
    <tr><td>YouTube</td><td><span class="badge done">Implemented</span></td>
        <td>InnerTube ANDROID/IOS clients; progressive and adaptive streams; captions. n-sig solver pending.</td></tr>
    <tr><td>YouTube Music</td><td><span class="badge partial">Partial</span></td>
        <td>Recognised as YouTube; audio-only extraction not tuned yet.</td></tr>
    <tr><td>SoundCloud</td><td><span class="badge done">Implemented</span></td>
        <td>client_id discovery, track resolve, HLS download through FFmpeg.</td></tr>
    <tr><td>Vimeo</td><td><span class="badge partial">Partial</span></td>
        <td>Progressive downloads; DASH/HLS use the FFmpeg pipeline.</td></tr>
    <tr><td>Bilibili</td><td><span class="badge partial">Partial</span></td>
        <td>Player API implemented; the site's WAF may block some requests.</td></tr>
    <tr><td>TikTok</td><td><span class="badge partial">Partial</span></td>
        <td>Parser implemented; the signed API may require a solver.</td></tr>
    <tr><td>Facebook</td><td><span class="badge partial">oEmbed</span></td>
        <td>Public oEmbed metadata resolution.</td></tr>
    <tr><td>Dailymotion</td><td><span class="badge partial">oEmbed</span></td>
        <td>Public oEmbed metadata resolution.</td></tr>
    <tr><td>Flickr</td><td><span class="badge partial">oEmbed</span></td>
        <td>Public oEmbed metadata / photo resolution.</td></tr>
    <tr><td>Twitch</td><td><span class="badge">Stub</span></td><td>Recognised; parser pending.</td></tr>
    <tr><td>Rumble</td><td><span class="badge partial">Implemented</span></td>
        <td>Embed-page MP4 extraction; the live site returned 403 from the build/test network, so end-to-end needs a residential connection or proxy.</td></tr>
    <tr><td>Tumblr</td><td><span class="badge">Stub</span></td><td>Recognised; parser pending.</td></tr>
    <tr><td>Likee</td><td><span class="badge">Stub</span></td><td>Recognised; parser pending.</td></tr>
    <tr><td>Nico (Niconico)</td><td><span class="badge">Stub</span></td><td>Recognised; parser pending.</td></tr>
    <tr><td>Naver</td><td><span class="badge">Stub</span></td><td>Recognised; parser pending.</td></tr>
    <tr><td>Rai</td><td><span class="badge">Stub</span></td><td>Recognised; parser pending.</td></tr>
    <tr><td>BitChute</td><td><span class="badge">Stub</span></td><td>Recognised; parser pending.</td></tr>
    <tr><td>Instagram</td><td><span class="badge">Stub</span></td><td>Recognised; parser pending.</td></tr>
    <tr><td>XVideos</td><td><span class="badge partial">Implemented</span></td>
        <td>Page-scrape MP4 extraction; route through the proxy in Preferences → Connection. Not verified from this network.</td></tr>
    <tr><td>XNXX</td><td><span class="badge partial">Implemented</span></td>
        <td>Page-scrape MP4 extraction; route through the proxy in Preferences → Connection. Not verified from this network.</td></tr>
    <tr><td>RedTube</td><td><span class="badge partial">Implemented</span></td>
        <td>Page-scrape MP4 extraction; route through the proxy in Preferences → Connection. Not verified from this network.</td></tr>
    <tr><td>Vine</td><td><span class="badge">Legacy</span></td><td>Site defunct; retained per scope decision.</td></tr>
    <tr><td>Megavideo</td><td><span class="badge">Legacy</span></td><td>Site defunct; retained per scope decision.</td></tr>
  </tbody>
</table>

<div class="note">
  Stub services are recognised so the app can report them clearly instead of
  treating the link as a generic file. Parser work continues after the M6–M10
  milestones.
</div>

<h2>Optional yt-dlp fallback</h2>
<p>
  Preferences → Advanced can enable a pinned <strong>yt-dlp</strong> resolver
  that handles sites our built-in parsers miss or that block this network.
  Built-in MIT parsers always run first; yt-dlp is used when a dedicated parser
  fails or no built-in parser claims the URL.
</p>
