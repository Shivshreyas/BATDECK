(() => {
  const byId = id => document.getElementById(id);
  const dialog = byId('firmware-preview');
  const image = byId('preview-frame');
  const status = byId('preview-feedback');
  const view = byId('preview-view');
  const media = byId('preview-media');
  const weather = byId('preview-weather');
  const live = byId('preview-live');
  const art = byId('preview-art');
  const gpu = byId('preview-gpu');
  let volume = 72;
  let revision = 0;
  let start = null;
  let rendering = false;

  async function render(touch) {
    const request = ++revision;
    rendering = true;
    status.textContent = 'Rendering firmware…';
    try {
      const reply = await api('command/firmware-preview', {
        view: view.value, media: media.value, weather: weather.value, live: live.checked,
        art: art.checked, gpu: gpu.checked, volume, touch,
      });
      if (request !== revision || !dialog.open) return;
      image.src = 'data:image/png;base64,' + reply.frame;
      image.hidden = false;
      image.toggleAttribute('data-live', live.checked);
      const active = reply.visible.screen === 'ambient' ? 'ambient'
        : reply.visible.view === 'dashboard' && reply.visible.mode === 'focus' ? 'focus' : reply.visible.view;
      const activeOption = active === 'keys' ? 'shortcuts' : active;
      if (Array.from(view.options).some(option => option.value === activeOption)) view.value = activeOption;
      if (!live.checked) {
        if (reply.state.volume >= 0) volume = reply.state.volume;
        if (media.value !== 'none') media.value = reply.state.playing ? 'playing' : 'paused';
      }
      const action = reply.events.find(event => event.type === 'dashboard-quick');
      status.textContent = action ? 'Simulated action: ' + action.do
        : live.checked ? 'Read-only companion data. Select Refresh for a new reading.'
        : 'Simulation only. Tap, swipe or drag on the panel.';
    } catch (error) {
      if (request !== revision) return;
      image.hidden = true;
      status.textContent = error.message;
    } finally {
      if (request === revision) rendering = false;
    }
  }

  function point(event) {
    const bounds = image.getBoundingClientRect();
    return [
      Math.max(0, Math.min(799, Math.floor(800 * (event.clientX - bounds.left) / bounds.width))),
      Math.max(0, Math.min(479, Math.floor(480 * (event.clientY - bounds.top) / bounds.height))),
    ];
  }

  image.addEventListener('pointerdown', event => {
    if (rendering || live.checked || !event.isPrimary || event.button !== 0) return;
    start = point(event);
    image.setPointerCapture(event.pointerId);
  });
  image.addEventListener('pointerup', event => {
    if (!start || !event.isPrimary) return;
    const touch = [...start, ...point(event)];
    start = null;
    render(touch);
  });
  image.addEventListener('pointercancel', () => { start = null; });
  for (const control of [view, media, weather, art, gpu, live]) {
    control.addEventListener('change', () => render());
  }
  byId('preview-refresh').addEventListener('click', () => render());
  const capture = byId('deck-screen-capture');
  capture.addEventListener('click', async () => {
    capture.disabled = true;
    capture.textContent = 'Capturing…';
    try {
      const {token} = await api('command/capture-screen', {});
      const deadline = Date.now() + 65000;
      while (Date.now() < deadline) {
        await new Promise(resolve => setTimeout(resolve, 600));
        const result = await api('command/capture-screen', {token});
        if (result.png) {
          const link = document.createElement('a');
          link.download = 'BATDECK-screen.png';
          link.href = 'data:image/png;base64,' + result.png;
          link.click();
          return;
        }
      }
      throw new Error('No screenshot arrived. Check that the updated deck is connected and awake.');
    } catch (error) {
      showError(error);
    } finally {
      capture.disabled = false;
      capture.textContent = 'Capture Deck Screen';
    }
  });
  byId('firmware-preview-open').addEventListener('click', () => {
    dialog.showModal();
    render();
  });
  byId('firmware-preview-close').addEventListener('click', () => dialog.close());
  dialog.addEventListener('close', () => { ++revision; start = null; });
})();
