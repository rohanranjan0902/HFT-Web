"use client";

import { OrderBook } from "../components/OrderBook";
import { OrderForm } from "../components/OrderForm";
import { useEngine } from "../lib/engine";

export default function Page() {
  const engine = useEngine();

  return (
    <main>
      <section style={{ display: 'grid', gridTemplateColumns: '360px 1fr', gap: 24 }}>
        <div>
          <div style={{ background: '#0f172a', border: '1px solid #1f2937', borderRadius: 8, padding: 16 }}>
            <h2 style={{ marginTop: 0, fontSize: 16 }}>Submit Order</h2>
            <OrderForm onSubmit={engine.submit} />
          </div>
          <div style={{ marginTop: 16, background: '#0f172a', border: '1px solid #1f2937', borderRadius: 8, padding: 16, fontSize: 13 }}>
            <b>Best Bid:</b> {engine.bestBid > 0 ? `$${(engine.bestBid/100).toFixed(2)}` : '-'}<br />
            <b>Best Ask:</b> {engine.bestAsk > 0 ? `$${(engine.bestAsk/100).toFixed(2)}` : '-'}<br />
            <b>Spread:</b> {engine.bestBid>0 && engine.bestAsk>0 ? `$${((engine.bestAsk-engine.bestBid)/100).toFixed(2)}` : '-'}
          </div>
        </div>
        <div>
          <div style={{ background: '#0f172a', border: '1px solid #1f2937', borderRadius: 8, padding: 16 }}>
            <h2 style={{ marginTop: 0, fontSize: 16 }}>Order Book (AAPL)</h2>
            <OrderBook bids={engine.bids} asks={engine.asks} depth={10} />
          </div>
        </div>
      </section>
    </main>
  );
}
