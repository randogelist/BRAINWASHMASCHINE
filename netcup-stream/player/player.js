(() => {
  'use strict';
  const $ = id => document.getElementById(id);
  const video = $('screen');
  const native = !!video.canPlayType('application/vnd.apple.mpegurl');
  const safari = /Apple/.test(navigator.vendor) || /iPhone|iPad|iPod/.test(navigator.userAgent);
  const useHls = !(native && safari) && window.Hls && Hls.isSupported();
  let active = null, session = null, state = 'idle', finished = false;
  let retryAfter = 0, failures = 0, timer, polling = false;
  function write(id, text) {
    if ($(id).textContent !== text) $(id).textContent = text;
  }
  function lamp(mode, text) {
    document.body.dataset.signal = mode;
    write('state', text);
  }
  function show(heading, detail, prompt = false) {
    write('heading', heading);
    write('detail', detail);
    $('slate').hidden = false;
    $('start').hidden = !prompt;
    $('controls').hidden = true;
    $('edge').hidden = true;
    video.controls = false;
  }
  function idle() {
    lamp('off', 'Off air');
    show(finished ? 'Broadcast ended' : 'Standing by',
      finished ? 'The next broadcast will start here automatically.' :
      'Playback starts when the broadcast goes live.');
  }
  function detach() {
    const current = active;
    if (!current) return;
    active = null;
    if (current.hls) current.hls.destroy();
    video.pause();
    video.removeAttribute('src');
    video.load();
  }
  function done() {
    finished = true;
    detach();
    idle();
  }
  function retry(current) {
    if (!current || active !== current) return;
    if (state === 'ending' && current.shown) {
      done();
      return;
    }
    detach();
    retryAfter = Date.now() + Math.min(12000, 1200 * (2 ** failures++));
    lamp('wait', 'Reconnecting');
    show('Signal interrupted', 'Trying to reconnect automatically.');
  }
  async function play(current) {
    if (!current || active !== current) return;
    current.waitingForClick = false;
    current.progress = Date.now();
    try {
      await video.play();
    } catch (error) {
      if (active !== current) return;
      if (error.name === 'NotAllowedError') {
        current.waitingForClick = true;
        lamp('live', 'On air');
        show('Ready to watch', 'Start playback to join the broadcast.', true);
      } else if (error.name !== 'AbortError') retry(current);
    }
  }
  function connect() {
    if (!native && !useHls) {
      lamp('off', 'Unavailable');
      show('Playback unavailable', 'Try a recent version of Safari, Firefox, Chrome or Edge with HLS enabled.');
      return;
    }
    const current = { progress: Date.now(), shown: false, waitingForClick: false, hls: null };
    active = current;
    lamp('wait', 'Joining');
    show('Joining live', 'Preparing playback.');
    const source = './live.m3u8?s=' + encodeURIComponent(session);
    try {
      if (useHls) {
        const hls = current.hls = new Hls({
          liveSyncDurationCount: 3, liveMaxLatencyDurationCount: 10,
          maxBufferLength: 30, backBufferLength: 30, lowLatencyMode: false
        });
        hls.on(Hls.Events.ERROR, (_, data) => {
          if (data.fatal) retry(current);
        });
        hls.on(Hls.Events.MANIFEST_PARSED, () => play(current));
        hls.loadSource(source);
        hls.attachMedia(video);
      } else {
        video.src = source;
        play(current);
      }
    } catch (_) {
      retry(current);
    }
  }
  function update(data) {
    if (!['idle', 'buffering', 'live', 'ending'].includes(data.state)) throw Error('Invalid status');
    if (data.state !== 'idle' && !data.session) throw Error('Missing session');
    state = data.state;
    if (state === 'idle') {
      detach();
      session = null;
      idle();
      return;
    }
    if (session !== data.session) {
      detach();
      session = data.session;
      finished = false;
      failures = 0;
      retryAfter = 0;
    }
    if (finished) return;
    if (active) {
      const stalled = !active.waitingForClick && (!active.shown || !video.paused)
        && Date.now() - active.progress > 20000;
      if (stalled) retry(active);
      updateEdge();
      return;
    }
    if (state === 'buffering') {
      lamp('wait', 'Buffering');
      show('Starting soon', 'Preparing the first few seconds of video.');
    } else if (Date.now() >= retryAfter) connect();
  }
  async function poll() {
    if (polling) return;
    polling = true;
    clearTimeout(timer);
    const controller = new AbortController();
    const timeout = setTimeout(() => controller.abort(), 6500);
    try {
      const res = await fetch('./status.json', { cache: 'no-store', credentials: 'omit', signal: controller.signal });
      if (!res.ok) throw Error('No status');
      update(await res.json());
    } catch (_) {
      if (!active && !finished) {
        lamp('wait', 'Reconnecting');
        show('Waiting for signal', 'Checking the connection again in a few seconds.');
      }
    } finally {
      clearTimeout(timeout);
      polling = false;
      timer = setTimeout(poll, 3000);
    }
  }
  function updateEdge() {
    const ranges = video.seekable;
    $('edge').hidden = !active || state !== 'live' || !ranges.length ||
      ranges.end(ranges.length - 1) - video.currentTime < 13;
  }
  function updateSound() {
    const audible = !video.muted && video.volume > 0;
    $('sound').classList.toggle('audible', audible);
    write('soundLabel', audible ? 'Mute' : 'Unmute');
  }
  video.addEventListener('playing', () => {
    if (!active) return;
    active.shown = true;
    active.progress = Date.now();
    failures = 0;
    lamp('live', 'On air');
    video.controls = true;
    $('slate').hidden = true;
    $('controls').hidden = false;
    write('activity', '');
    updateSound();
    updateEdge();
  });
  video.addEventListener('timeupdate', () => {
    if (active && !video.paused) active.progress = Date.now();
  });
  video.addEventListener('play', () => {
    if (active) active.progress = Date.now();
  });
  video.addEventListener('pause', () => {
    if (active && !video.ended) write('activity', 'Paused');
  });
  video.addEventListener('waiting', () => {
    if (active && !video.paused) write('activity', 'Buffering…');
  });
  video.addEventListener('ended', () => {
    if (active && video.ended) done();
  });
  video.addEventListener('error', () => {
    if (video.error) retry(active);
  });
  video.addEventListener('volumechange', updateSound);
  $('start').onclick = () => play(active);
  $('sound').onclick = () => {
    if (video.volume === 0) {
      video.volume = 0.75;
      video.muted = false;
    } else video.muted = !video.muted;
  };
  $('full').hidden = !(video.requestFullscreen || video.webkitEnterFullscreen || video.webkitRequestFullscreen);
  $('full').onclick = async () => {
    try {
      if (video.requestFullscreen) await video.requestFullscreen();
      else if (video.webkitEnterFullscreen) video.webkitEnterFullscreen();
      else video.webkitRequestFullscreen();
    } catch (_) {
      write('activity', 'Fullscreen unavailable');
    }
  };
  $('edge').onclick = () => {
    const ranges = video.seekable;
    if (!active || !ranges.length) return;
    const sync = active.hls && active.hls.liveSyncPosition;
    const i = ranges.length - 1;
    video.currentTime = Number.isFinite(sync) ? sync : Math.max(ranges.start(i), ranges.end(i) - 6);
    play(active);
  };
  document.addEventListener('visibilitychange', () => {
    if (!document.hidden) poll();
  });
  window.addEventListener('online', poll);
  video.muted = true;
  updateSound();
  poll();
})();
