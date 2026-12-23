// Ignoring attention messages: the Ignore button on the Overview and the Checks card in Logs.
import { flushPromises } from '@vue/test-utils'
import { afterEach, describe, expect, it, vi } from 'vitest'
import NvAttention from '../../../src_assets/common/assets/web/nova/components/NvAttention.vue'
import HealthPanel from '../../../src_assets/common/assets/web/nova/pages/logs/HealthPanel.vue'
import { mountNova } from './helpers.js'

afterEach(() => vi.unstubAllGlobals())
const button = (w, text) => w.findAll('button').find((b) => b.text() === text)

describe('ignoring attention messages', () => {
  it('offers Ignore only for messages the host can remember', async () => {
    const w = mountNova(NvAttention, { props: { issues: [{ id: 'a', title: 'A', canIgnore: true }] } })
    await button(w, 'Ignore').trigger('click')
    expect(w.emitted('ignore')[0][0].id).toBe('a')
    await w.setProps({ issues: [{ id: 'log', title: 'From the log' }] })
    expect(button(w, 'Ignore')).toBeUndefined()
    w.unmount()
  })

  it('ignores a check in Logs and shows it again', async () => {
    vi.stubGlobal('fetch', vi.fn(async () => new Response('{"status":true}', { status: 200, headers: { 'Content-Type': 'application/json' } })))
    const w = mountNova(HealthPanel, { props: { load: async () => ({ checks: [{ id: 'mic', status: 'warn', title: 'Mic', detail: 'x', ignored: false }] }) } })
    await flushPromises()
    await button(w, 'Ignore').trigger('click')
    await flushPromises()
    const sent = fetch.mock.calls.find(([url]) => String(url).includes('/api/health/ignore'))
    expect(JSON.parse(sent[1].body)).toEqual({ id: 'mic', ignored: true })
    expect(w.text()).toContain('Ignored')
    await button(w, 'Show again').trigger('click')
    await flushPromises()
    expect(button(w, 'Ignore')).toBeDefined()
    w.unmount()
  })
})
