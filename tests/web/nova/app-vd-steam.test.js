import { afterEach, describe, expect, it } from 'vitest'
import { nextTick } from 'vue'

import { mountNova } from './helpers.js'
import { buildPayload, formFromApp, runsSteam } from '../../../src_assets/common/assets/web/nova/pages/apps/appForm.js'
import AppEditor from '../../../src_assets/common/assets/web/nova/pages/apps/AppEditor.vue'

const STEAM_GAME = { name: 'Portal 2', cmd: 'steam steam://rungameid/620' }

describe('Steam on a virtual display (nova-vd-steam)', () => {
  afterEach(() => {
    document.body.innerHTML = ''
  })

  it('recognises Steam commands like the host does', () => {
    expect(runsSteam(STEAM_GAME)).toBe(true)
    expect(runsSteam({ cmd: '/usr/games/steam -applaunch 620' })).toBe(true)
    expect(runsSteam({ cmd: 'flatpak run com.valvesoftware.Steam steam://rungameid/620' })).toBe(true)
    expect(runsSteam({ cmd: 'lutris lutris:rungameid/3' })).toBe(false)
    expect(runsSteam({ cmd: '/opt/steamy/bin/game' })).toBe(false)
  })

  it('stores the choice and leaves the key out when it follows the host setting', () => {
    const form = formFromApp(STEAM_GAME, 0, 'linux')
    expect(form['nova-vd-steam']).toBe('')
    expect(buildPayload(form)).not.toHaveProperty('nova-vd-steam')
    form['nova-vd-steam'] = 'refuse'
    expect(buildPayload(form)['nova-vd-steam']).toBe('refuse')
    expect(formFromApp({ ...STEAM_GAME, 'nova-vd-steam': 'bogus' }, 0, 'linux')['nova-vd-steam']).toBe('')
  })

  it('shows the option only for Steam games on Linux', async () => {
    const w = mountNova(AppEditor, { props: { open: true, app: STEAM_GAME, index: 0, platform: 'linux' } })
    await nextTick()
    expect(document.body.textContent).toContain('If Steam is already open on the host')
    w.unmount()
    mountNova(AppEditor, { props: { open: true, app: { name: 'Game', cmd: '/usr/games/supertuxkart' }, index: 0, platform: 'linux' } })
    await nextTick()
    expect(document.body.textContent).not.toContain('If Steam is already open on the host')
  })
})
