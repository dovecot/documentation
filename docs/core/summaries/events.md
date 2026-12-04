---
layout: doc
title: All Events
dovecotlinks:
  summary_events:
    hash: all-dovecot-events
    text: All Dovecot Events
---

<script setup>
import EventCategoriesComponent from '@components/EventCategoriesComponent.vue'
import EventReasonsComponent from '@components/EventReasonsComponent.vue'
import EventsComponent from '@components/EventsComponent.vue'
</script>

# All Dovecot Events

## Events

<EventsComponent />

## Event Categories

<EventCategoriesComponent :show_type="true" />

## Event Reasons

<EventReasonsComponent />
