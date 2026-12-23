//claude: save game
// Runs before the game starts in the browser: keeps the game's save/ folder in the site's own storage (IndexedDB),
// and waits until an earlier save has been copied back in, so the game can see it at launch.
// The game copies save/ out again after every save (FS.syncfs(false) in src/game/SaveGame.cpp).
Module.preRun = Module.preRun || [];
Module.preRun.push(function () {
  FS.mkdir('/save');
  FS.mount(IDBFS, {}, '/save');
  addRunDependency('load-save');
  FS.syncfs(true, function (err) {
    if (err) console.warn('Kunne ikke hente lagret spill:', err);
    removeRunDependency('load-save');
  });
});
//claude: save game done
