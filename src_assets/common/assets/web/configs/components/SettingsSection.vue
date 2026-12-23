<script setup>
/**
 * One Settings section: heading and summary, then a card of settings. The Encoder
 * section also lists the settings of the encoder in use.
 *
 * Props: section ({ id, title, summary, panel, items, primaryGroups }) where items are
 *        [{ kind: 'field', key } | { kind: 'heading', title }], groups are
 *        [{ id, title, detected, items }], panel names a status/actions component shown above
 *        the settings; config, platform, errors, dirtyKeys (unsaved option keys).
 * Emits: update(key, value), reset(key), touch(key).
 */
import { computed } from 'vue'
import { useI18n } from 'vue-i18n'
import NvBadge from '../../nova/components/NvBadge.vue'
import LibraryMetadataPanel from './LibraryMetadataPanel.vue'
import SettingField from './SettingField.vue'
import { encoderSummary, useHostProbes } from '../hostProbes.js'

const props = defineProps({
  section: { type: Object, required: true },
  config: { type: Object, required: true },
  platform: { type: String, required: true },
  errors: { type: Object, default: () => ({}) },
  dirtyKeys: { type: Array, default: () => [] },
})
const emit = defineEmits(['update', 'reset', 'touch'])
const { t } = useI18n()

const probes = useHostProbes()
/** "NVENC on GeForce GTX 1080 Ti · H.264, HEVC" when the host reports its encoder. */
const detected = computed(() => (probes.hostInfo.value ? encoderSummary(t) : ''))

const PANELS = { LibraryMetadataPanel }
const panel = computed(() => PANELS[props.section.panel] || null)
/** Whether an option of this section has unsaved changes. */
const sectionDirty = computed(() => props.section.items.some((i) => i.kind === 'field' && props.dirtyKeys.includes(i.key)))
</script>

<template>
  <section :id="section.id" class="nv-settings-section" :aria-labelledby="`${section.id}-title`" tabindex="-1">
    <div class="nv-settings-section__head">
      <h2 :id="`${section.id}-title`" class="nv-settings-section__title">{{ section.title }}</h2>
      <p v-if="section.summary" class="nv-settings-section__summary">{{ section.summary }}</p>
      <p v-if="section.id === 'encoder' && detected" class="nv-settings-section__detected">
        <span class="nv-settings-section__dot" aria-hidden="true" />{{ detected }}
      </p>
    </div>

    <component :is="panel" v-if="panel" :dirty="sectionDirty" />

    <div v-if="section.items.length" class="nv-settings-card">
      <template v-for="item in section.items" :key="item.kind === 'field' ? item.key : `h-${item.title}`">
        <h3 v-if="item.kind === 'heading'" class="nv-settings-card__subhead">{{ item.title }}</h3>
        <SettingField v-else :option-key="item.key" :value="config[item.key]" :config="config" :platform="platform"
                      :error="errors[item.key] || null" @update="(k, v) => emit('update', k, v)"
                      @reset="(k) => emit('reset', k)" @touch="(k) => emit('touch', k)" />
      </template>
    </div>

    <div v-for="group in section.primaryGroups || []" :key="group.id" class="nv-settings-group">
      <div class="nv-settings-group__head">
        <h3 class="nv-settings-group__title">{{ group.title }}</h3>
        <NvBadge v-if="group.detected" variant="success">{{ t('nova.settings.in_use') }}</NvBadge>
      </div>
      <div class="nv-settings-card">
        <SettingField v-for="item in group.items" :key="item.key" :option-key="item.key" :value="config[item.key]"
                      :config="config" :platform="platform" :error="errors[item.key] || null"
                      @update="(k, v) => emit('update', k, v)" @reset="(k) => emit('reset', k)" @touch="(k) => emit('touch', k)" />
      </div>
    </div>

  </section>
</template>

<style>
@layer components {
  .nv-settings-section {
    display: flex;
    flex-direction: column;
    gap: var(--nv-space-3);
    scroll-margin-top: var(--nv-space-6);
  }

  .nv-settings-section:focus {
    outline: none;
  }

  .nv-settings-section__head {
    display: flex;
    flex-direction: column;
    gap: 2px;
  }

  .nv-settings-section__title {
    margin: 0;
    font-size: var(--nv-text-lg);
    font-weight: 600;
  }

  .nv-settings-section__summary {
    margin: 0;
    font-size: var(--nv-text-sm);
    color: var(--nv-text-secondary);
  }

  .nv-settings-section__detected {
    display: flex;
    align-items: center;
    gap: var(--nv-space-2);
    margin: var(--nv-space-1) 0 0;
    font-size: var(--nv-text-sm);
    color: var(--nv-text);
  }

  .nv-settings-section__dot {
    width: 8px;
    height: 8px;
    border-radius: var(--nv-radius-pill);
    background: var(--nv-success);
    flex-shrink: 0;
  }

  .nv-settings-card {
    border-radius: var(--nv-radius-lg);
    background: var(--nv-surface);
    border: 1px solid var(--nv-border);
  }

  .nv-settings-card__subhead {
    margin: 0;
    padding: var(--nv-space-4) var(--nv-space-5) var(--nv-space-2);
    border-bottom: 1px solid var(--nv-border);
    font-size: var(--nv-text-sm);
    font-weight: 600;
    color: var(--nv-text-secondary);
  }

  .nv-settings-group {
    display: flex;
    flex-direction: column;
    gap: var(--nv-space-2);
    margin-top: var(--nv-space-2);
  }

  .nv-settings-group__head {
    display: flex;
    align-items: center;
    gap: var(--nv-space-2);
  }

  .nv-settings-group__title {
    margin: 0;
    font-size: var(--nv-text-md);
    font-weight: 600;
  }

  @media (max-width: 699px) {
    .nv-settings-card__subhead {
      padding: var(--nv-space-3) var(--nv-space-4) var(--nv-space-2);
    }
  }
}
</style>
