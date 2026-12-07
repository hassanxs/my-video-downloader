---
layout: default
title: Supported services — My Video Downloader
description: Status of each supported service/parser in My Video Downloader.
---

<h1>Supported services</h1>
<p class="lead">
  The product targets 24 services, plus X/Twitter as a bonus resolver. Built-in
  MIT parsers run first; an optional pinned <strong>yt-dlp</strong> backend can
  retry anything a built-in parser misses or fails on.
</p>

<table>
  <thead><tr><th>Service</th><th>Status</th><th>Notes</th></tr></thead>
  <tbody>
    <tr><td>YouTube</td><td><span class="badge done">Implemented</span></td>
        <td>InnerTube TV/visionOS clients; highest-resolution selection (4K/8K verified); adaptive merge; captions.</td></tr>
    <tr><td>X / Twitter</td><td><span class="badge done">Bonus · verified</span></td>
        <td>Syndication API + page fallback; accepts vxtwitter/fxtwitter/fixupx/fixvx.</td></tr>
    <tr><td>RaiPlay</td><td><span class="badge done">Verified via proxy</span></td>
        <td>Reads embedded player JSON (<code>content_url</code>) and follows the relinker.</td></tr>
    <tr><td>SoundCloud</td><td><span class="badge done">Implemented</span></td>
        <td>client_id discovery, track resolve, HLS through FFmpeg.</td></tr>
    <tr><td>Vimeo</td><td><span class="badge partial">Partial</span></td>
        <td>Progressive downloads; DASH/HLS use the FFmpeg pipeline.</td></tr>
    <tr><td>Bilibili</td><td><span class="badge partial">Partial</span></td>
        <td>Player API implemented; site WAF may block some requests.</td></tr>
    <tr><td>TikTok</td><td><span class="badge partial">Partial</span></td>
        <td>oEmbed → page scrape → public resolver; may be IP/captcha-gated.</td></tr>
    <tr><td>Twitch</td><td><span class="badge partial">Fallback</span></td>
        <td>Token API changed; use the yt-dlp fallback for VODs/live.</td></tr>
    <tr><td>Facebook</td><td><span class="badge partial">oEmbed</span></td>
        <td>Public oEmbed metadata resolution.</td></tr>
    <tr><td>Dailymotion</td><td><span class="badge partial">oEmbed</span></td>
        <td>Public oEmbed metadata resolution.</td></tr>
    <tr><td>Flickr</td><td><span class="badge partial">oEmbed</span></td>
        <td>Public oEmbed metadata / photo resolution.</td></tr>
    <tr><td>Rumble</td><td><span class="badge partial">Implemented</span></td>
        <td>Embed-page MP4 extraction. Edge-blocked on some networks; unverified there.</td></tr>
    <tr><td>BitChute</td><td><span class="badge partial">Implemented</span></td>
        <td>Embed-page MP4 extraction. Challenge-gated on some networks.</td></tr>
    <tr><td>XVideos / XNXX / RedTube</td><td><span class="badge partial">Implemented</span></td>
        <td>Page-scrape MP4 extraction; proxy-aware. CDN-reset observed on one test network.</td></tr>
    <tr><td>Niconico</td><td><span class="badge partial">Page scrape</span></td>
        <td>Registered resolver; needs a reachable network to verify.</td></tr>
    <tr><td>Naver TV</td><td><span class="badge partial">Page scrape</span></td>
        <td>Registered resolver; listings are JS-rendered, real link needed to verify.</td></tr>
    <tr><td>Likee</td><td><span class="badge partial">Page scrape</span></td>
        <td>Registered resolver; challenge pages observed on one test network.</td></tr>
    <tr><td>Tumblr</td><td><span class="badge partial">Page scrape</span></td>
        <td>Registered resolver; explore pages blocked on one test network.</td></tr>
    <tr><td>Instagram</td><td><span class="badge partial">Page scrape</span></td>
        <td>Registered resolver; reel links need a reachable network to verify.</td></tr>
    <tr><td>Vine</td><td><span class="badge">Legacy</span></td><td>Site defunct; retained per scope decision.</td></tr>
    <tr><td>Megavideo</td><td><span class="badge">Legacy</span></td><td>Site defunct; retained per scope decision.</td></tr>
  </tbody>
</table>

<div class="note">
  Some resolvers are marked <em>implemented/unverified</em> because the site or
  its CDN blocks automated access from the current network path. Parser code is
  present; behaviour depends on egress. Enabling <strong>yt-dlp fallback</strong>
  (Preferences → Advanced) retries these automatically when a built-in parser
  fails.
</div>

<h2>Optional yt-dlp fallback</h2>
<p>
  A pinned static yt-dlp build can be downloaded from Preferences → Advanced.
  It handles sites our built-in parsers miss or that block this network;
  built-in parsers always run first.
</p>
