// Copyright (C) 2026 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

//! SDV tracing subscriber sample for Rust.
//! Contains a simple implementation of the Subscriber trait.
//! https://docs.rs/tracing/latest/tracing/subscriber/trait.Subscriber.html

use std::{cell::RefCell, collections::HashMap, sync::atomic::AtomicU64, sync::Mutex};

use thread_local::ThreadLocal;

use tracing_core::span::Current;

use tracing::{field::Visit, span, Event, Id, Metadata};

/// A Subscriber for tracing.
pub struct SimpleSubscriber {
    // Atomic counter to assign IDs to spans.
    ids: AtomicU64,

    // Per-thread stack of currently active spans.
    span_stacks: ThreadLocal<RefCell<Vec<Id>>>,

    // Per-span information we track.
    spans: Mutex<HashMap<Id, SpanInfo>>,
}

struct SpanInfo {
    // Span metadata like name, verbosity level, location etc.
    // https://docs.rs/tracing/latest/tracing/struct.Metadata.html
    pub metadata: &'static Metadata<'static>,

    // Field values as pairs (field name, field value).
    pub field_values: Vec<(String, String)>,

    // Prior spans recorded via `record_follows_from`.
    // This span follows the spans in `priors`. This is a causal relationship rather than a
    // parent-child one, e.g. if a future spawns several background tasks, these tasks are
    // caused-by the span of the future but are not included in it.
    // This field is not logged anywhere in this sample and only included for illustration.
    // https://docs.rs/tracing/latest/tracing/subscriber/trait.Subscriber.html#tymethod.record_follows_from
    pub priors: Vec<Id>,
}

impl SpanInfo {
    fn new(span: &span::Attributes) -> Self {
        let mut info = SpanInfo { metadata: span.metadata(), field_values: vec![], priors: vec![] };
        // Visit the fields in the passed span and store them in string form.
        // https://docs.rs/tracing/latest/tracing/span/struct.Attributes.html#method.record
        span.values().record(&mut info);
        info
    }
}

// Visitor implementation to store recorded fields.
// https://docs.rs/tracing/latest/tracing/field/trait.Visit.html
impl Visit for SpanInfo {
    // Stores the field name and a debug representation for the value in `field_values`.
    // The Visitor trait provides several `record_*` methods for various types but this is the only
    // required one - the rest are forwarded here by default.
    fn record_debug(&mut self, field: &tracing::field::Field, value: &dyn std::fmt::Debug) {
        self.field_values.push((field.name().to_string(), format!("{value:?}")));
    }
}

impl tracing::Subscriber for SimpleSubscriber {
    // Returns true if a span or event with the specified metadata would be recorded.
    // https://docs.rs/tracing/latest/tracing/subscriber/trait.Subscriber.html#tymethod.enabled
    fn enabled(&self, _metadata: &Metadata<'_>) -> bool {
        true
    }

    // Visit the construction of a new span, returning a new span ID for the span being constructed.
    // https://docs.rs/tracing/latest/tracing/subscriber/trait.Subscriber.html#tymethod.new_span
    fn new_span(&self, span: &span::Attributes<'_>) -> Id {
        let id = Id::from_u64(self.ids.fetch_add(1, std::sync::atomic::Ordering::SeqCst));
        self.spans.lock().unwrap().insert(id.clone(), SpanInfo::new(span));
        id
    }

    // Record a set of values on a span.
    // https://docs.rs/tracing/latest/tracing/subscriber/trait.Subscriber.html#tymethod.record
    fn record(&self, span: &Id, values: &span::Record<'_>) {
        let mut spans = self.spans.lock().unwrap();
        values.record(spans.get_mut(span).unwrap());
    }

    // Adds an indication that span follows from the span with the id follows.
    // https://docs.rs/tracing/latest/tracing/subscriber/trait.Subscriber.html#tymethod.record_follows_from
    fn record_follows_from(&self, span: &Id, follows: &Id) {
        let mut spans = self.spans.lock().unwrap();
        spans.get_mut(span).unwrap().priors.push(follows.clone());
    }

    // Records that an `Event` has occurred.
    // https://docs.rs/tracing/latest/tracing/subscriber/trait.Subscriber.html#tymethod.event
    fn event(&self, event: &Event<'_>) {
        print!("{} event. Fields: {{ ", event.metadata().level());
        struct Printer;
        impl Visit for Printer {
            fn record_debug(&mut self, field: &tracing::field::Field, value: &dyn std::fmt::Debug) {
                print!(" {} = {:?}", field.name(), value);
            }
        }
        event.record(&mut Printer);
        println!(" }}");
    }

    // Records that a span has been entered.
    // https://docs.rs/tracing/latest/tracing/subscriber/trait.Subscriber.html#tymethod.enter
    fn enter(&self, span: &Id) {
        self.span_stacks.get_or_default().borrow_mut().push(span.clone());
        let spans = self.spans.lock().unwrap();
        let span_info = spans.get(span).unwrap();
        print!("Span entered: {}", span_info.metadata.name());
        if !span_info.field_values.is_empty() {
            print!(" {{ ");
            for (k, v) in &span_info.field_values {
                print!(" {k} = {v}");
            }
            print!(" }}");
        }
        println!()
    }

    // Records that a span has been exited.
    // https://docs.rs/tracing/latest/tracing/subscriber/trait.Subscriber.html#tymethod.exit
    fn exit(&self, span: &Id) {
        let cur_span = self.span_stacks.get().unwrap().borrow_mut().pop();
        if !cur_span.unwrap().eq(span) {
            panic!("Span does not match");
        }
        let spans = self.spans.lock().unwrap();
        let span = spans.get(span).unwrap();
        println!("Span exited: {}", span.metadata.name());
    }

    // Returns a type representing this subscriber’s view of the current span.
    // This is not a required method but we implement it since we track the current span.
    // `Current` comes from `tracing_core` and not `tracing`, so we need to import it separately.
    // https://docs.rs/tracing/latest/tracing/subscriber/trait.Subscriber.html#method.current_span
    fn current_span(&self) -> Current {
        let span_stack = self.span_stacks.get().unwrap().borrow();
        let cur_span = span_stack.last();
        if let Some(span) = cur_span {
            let spans = self.spans.lock().unwrap();
            let span_info = spans.get(span).unwrap();
            return Current::new(span.clone(), span_info.metadata);
        }
        Current::none()
    }
}

impl SimpleSubscriber {
    /// Returns a new subscriber.
    pub fn new() -> Self {
        // Span IDs must not be 0, so we start with 1.
        SimpleSubscriber {
            ids: AtomicU64::new(1),
            span_stacks: ThreadLocal::new(),
            spans: Mutex::new(HashMap::new()),
        }
    }
}

impl Default for SimpleSubscriber {
    fn default() -> Self {
        Self::new()
    }
}
