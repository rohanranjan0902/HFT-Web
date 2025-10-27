export function OrderForm({ onSubmit }: { onSubmit: (o: { side: 'BUY'|'SELL'; type: 'MARKET'|'LIMIT'; price?: number; quantity: number; symbol: string; }) => void }) {
  function handleSubmit(event: React.FormEvent<HTMLFormElement>) {
    event.preventDefault();
    const data = new FormData(event.currentTarget);
    const side = (data.get('side') as string) as 'BUY'|'SELL';
    const type = (data.get('type') as string) as 'MARKET'|'LIMIT';
    const quantity = Number(data.get('quantity'));
    const price = type === 'LIMIT' ? Math.round(Number(data.get('price') || 0) * 100) : undefined;
    const symbol = String(data.get('symbol') || 'AAPL');
    onSubmit({ side, type, price, quantity, symbol });
  }

  return (
    <form onSubmit={handleSubmit} style={{ display: 'grid', gap: 12 }}>
      <label style={{ display: 'grid', gap: 6, fontSize: 13 }}>
        <span>Symbol</span>
        <select name="symbol" defaultValue="AAPL" style={{ padding: 8, background: '#0b1220', color: '#e6e8eb', border: '1px solid #1f2937', borderRadius: 6 }}>
          <option value="AAPL">AAPL</option>
          <option value="MSFT">MSFT</option>
          <option value="GOOGL">GOOGL</option>
          <option value="TSLA">TSLA</option>
        </select>
      </label>

      <div style={{ display: 'grid', gridTemplateColumns: '1fr 1fr', gap: 8 }}>
        <label style={{ display: 'grid', gap: 6, fontSize: 13 }}>
          <span>Side</span>
          <select name="side" defaultValue="BUY" style={{ padding: 8, background: '#0b1220', color: '#e6e8eb', border: '1px solid #1f2937', borderRadius: 6 }}>
            <option value="BUY">Buy</option>
            <option value="SELL">Sell</option>
          </select>
        </label>
        <label style={{ display: 'grid', gap: 6, fontSize: 13 }}>
          <span>Type</span>
          <select name="type" defaultValue="LIMIT" style={{ padding: 8, background: '#0b1220', color: '#e6e8eb', border: '1px solid #1f2937', borderRadius: 6 }}>
            <option value="LIMIT">Limit</option>
            <option value="MARKET">Market</option>
          </select>
        </label>
      </div>

      <label style={{ display: 'grid', gap: 6, fontSize: 13 }}>
        <span>Quantity</span>
        <input name="quantity" type="number" min={1} defaultValue={100} step={1} required style={{ padding: 8, background: '#0b1220', color: '#e6e8eb', border: '1px solid #1f2937', borderRadius: 6 }} />
      </label>

      <label style={{ display: 'grid', gap: 6, fontSize: 13 }}>
        <span>Price (USD)</span>
        <input name="price" type="number" step="0.01" placeholder="e.g. 125.50" style={{ padding: 8, background: '#0b1220', color: '#e6e8eb', border: '1px solid #1f2937', borderRadius: 6 }} />
        <span style={{ fontSize: 12, color: '#9aa4af' }}>Ignored for market orders.</span>
      </label>

      <button type="submit" style={{ padding: '10px 12px', background: '#2563eb', color: 'white', border: 0, borderRadius: 6, cursor: 'pointer' }}>Submit</button>
    </form>
  );
}
