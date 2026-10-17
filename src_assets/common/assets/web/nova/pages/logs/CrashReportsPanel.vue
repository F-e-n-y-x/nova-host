<script setup>
/**
 * "Device reports" card: crash and error reports paired Nebula devices sent (GET /api/crash-reports).
 * Opening a row loads the full report. Hidden when the host has no report API.
 *
 * Props: load / loadOne (optional loaders for tests).
 */
import { onMounted, reactive, shallowRef } from 'vue'
import { useI18n } from 'vue-i18n'
import NvCard from '../../components/NvCard.vue'
import { apiFetch } from '../../../fetch_utils'

const props = defineProps({
  load: { type: Function, default: undefined },
  loadOne: { type: Function, default: undefined },
})
const { t } = useI18n()

const reports = shallowRef([])
const dir = shallowRef('')
const available = shallowRef(false)
const full = reactive({})

async function defaultLoad() {
  const r = await apiFetch('./api/crash-reports')
  return r.ok ? r.json() : null
}

async function defaultLoadOne(file) {
  const r = await apiFetch(`./api/crash-reports/${encodeURIComponent(file)}`)
  return r.ok ? r.text() : null
}

onMounted(async () => {
  try {
    const data = await (props.load || defaultLoad)()
    available.value = Array.isArray(data?.reports)
    reports.value = available.value ? data.reports : []
    dir.value = data?.dir || ''
  } catch {
    available.value = false
  }
})

async function open(event, file) {
  if (!event.target.open || full[file]) return
  full[file] = t('nova.common.loading')
  try {
    const text = await (props.loadOne || defaultLoadOne)(file)
    full[file] = text ? JSON.stringify(JSON.parse(text), null, 2) : t('nova.logs.reports_missing')
  } catch {
    full[file] = t('nova.logs.reports_missing')
  }
}
</script>

<template>
  <NvCard v-if="available" :title="t('nova.logs.reports_title')" class="nv-reports" flush>
    <p v-if="!reports.length" class="nv-reports__empty nv-secondary">{{ t('nova.logs.reports_empty') }}</p>
    <ul v-else class="nv-reports__list">
      <li v-for="r in reports" :key="r.file" :class="['nv-reports__row', `nv-reports__row--${r.kind}`]">
        <details @toggle="open($event, r.file)">
          <summary>
            <span class="nv-reports__kind">{{ r.kind || '?' }}</span>
            <span class="nv-reports__who">{{ r.client_name }} · {{ r.device }} · {{ r.app_version }}</span>
            <time class="nv-reports__time nv-secondary" :datetime="r.received_at">{{ r.received_at.replace('T', ' ').slice(0, 19) }}</time>
            <span class="nv-reports__msg">{{ r.message }}</span>
          </summary>
          <pre class="nv-reports__json">{{ full[r.file] }}</pre>
        </details>
      </li>
    </ul>
    <p v-if="dir" class="nv-reports__dir nv-secondary">{{ t('nova.logs.reports_dir', { dir }) }}</p>
  </NvCard>
</template>

<style>
@layer components {
  .nv-reports__empty,
  .nv-reports__dir {
    margin: 0;
    padding: var(--nv-space-3) var(--nv-space-5);
    font-size: var(--nv-text-sm);
    overflow-wrap: anywhere;
  }

  .nv-reports__list {
    margin: 0;
    padding: 0;
    list-style: none;
  }

  .nv-reports__row {
    padding: var(--nv-space-3) var(--nv-space-5);
    border-bottom: 1px solid var(--nv-divider);
  }

  .nv-reports__row summary {
    display: grid;
    grid-template-columns: auto 1fr;
    gap: 2px var(--nv-space-2);
    cursor: pointer;
  }

  .nv-reports__kind {
    font-weight: 600;
    text-transform: capitalize;
    color: var(--nv-warning);
  }

  .nv-reports__row--crash .nv-reports__kind,
  .nv-reports__row--native_crash .nv-reports__kind,
  .nv-reports__row--anr .nv-reports__kind {
    color: var(--nv-danger);
  }

  .nv-reports__who,
  .nv-reports__time {
    font-size: var(--nv-text-sm);
    min-width: 0;
    overflow-wrap: anywhere;
  }

  .nv-reports__time,
  .nv-reports__msg {
    grid-column: 1 / -1;
  }

  .nv-reports__msg {
    font-size: var(--nv-text-sm);
    overflow-wrap: anywhere;
  }

  .nv-reports__json {
    max-height: 360px;
    margin: var(--nv-space-2) 0 0;
    padding: var(--nv-space-2);
    overflow: auto;
    border-radius: var(--nv-radius-sm);
    background: var(--nv-raised);
    font-family: var(--nv-font-mono);
    font-size: var(--nv-text-xs);
    white-space: pre-wrap;
    overflow-wrap: anywhere;
  }
}
</style>
