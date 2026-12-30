/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
'use strict';
(async () => {
    const $ = id => document.getElementById(id);
    const status = (text, error = false) => {
        $('status').textContent = text;
        $('status').classList.toggle('error', error);
    };
    const game = window.game = new BatteryCheckGame({
        log: text => console.log(text),
        exit: message => {
            document.body.classList.remove('playing');
            if (message) {
                status(message + ' Load the page again to play.', true);
                $('ready').hidden = true;
            } else {
                location.reload();
            }
        },
    });
    const show = hasGame => {
        $('pick').hidden = hasGame;
        $('ready').hidden = !hasGame;
        status(hasGame ? 'Ready.' : 'Choose your own copy of the game. It stays in this browser.');
    };
    for (const id of ['folder', 'files']) {
        $(id).addEventListener('change', async () => {
            try {
                status('Copying the game…');
                $('pick').hidden = true;        // one at a time
                await game.importFiles($(id).files);
                show(true);
                $('play').focus();
            } catch (error) {
                show(false);
                status(error.message, true);
            }
            $(id).value = '';                   // so that the same choice counts again
        });
    }
    const start = fullScreen => {
        document.body.classList.add('playing');
        document.activeElement.blur();          // or Enter and Space would also be for the button
        game.start(fullScreen);
    };
    $('play').addEventListener('click', () => start(false));
    $('fullscreen').addEventListener('click', () => start(true));
    $('forget').addEventListener('click', async () => {
        await game.forget();
        show(false);
        $('files').focus();
    });
    $('open-licence').addEventListener('click', () => $('licence').showModal());
    try {
        show(await game.open());
    } catch (error) {
        status(error.message, true);
    }
})();
