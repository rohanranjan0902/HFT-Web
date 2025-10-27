import { clsx } from "clsx";

export function OrderBook({ bids, asks, depth = 10 }: { bids: [number, number][]; asks: [number, number][]; depth?: number; }) {
  const bidRows = bids.sort((a,b)=>b[0]-a[0]).slice(0, depth);
  const askRows = asks.sort((a,b)=>a[0]-b[0]).slice(0, depth);

  return (
    <div style={{ display: 'grid', gridTemplateColumns: '1fr 1fr', gap: 12 }}>
      <div>
        <div style={{ fontSize: 13, marginBottom: 6, color: '#9aa4af' }}>Bids</div>
        <table style={{ width: '100%', borderCollapse: 'collapse', fontSize: 13 }}>
          <thead>
            <tr>
              <th style={{ textAlign: 'left', padding: 6, borderBottom: '1px solid #1f2937', color: '#9aa4af' }}>Price</th>
              <th style={{ textAlign: 'right', padding: 6, borderBottom: '1px solid #1f2937', color: '#9aa4af' }}>Quantity</th>
            </tr>
          </thead>
          <tbody>
            {bidRows.map(([p, q]) => (
              <tr key={`b-${p}`} className={clsx('row')}>
                <td style={{ padding: 6, color: '#34d399' }}>${(p/100).toFixed(2)}</td>
                <td style={{ padding: 6, textAlign: 'right' }}>{q}</td>
              </tr>
            ))}
          </tbody>
        </table>
      </div>
      <div>
        <div style={{ fontSize: 13, marginBottom: 6, color: '#9aa4af' }}>Asks</div>
        <table style={{ width: '100%', borderCollapse: 'collapse', fontSize: 13 }}>
          <thead>
            <tr>
              <th style={{ textAlign: 'left', padding: 6, borderBottom: '1px solid #1f2937', color: '#9aa4af' }}>Price</th>
              <th style={{ textAlign: 'right', padding: 6, borderBottom: '1px solid #1f2937', color: '#9aa4af' }}>Quantity</th>
            </tr>
          </thead>
          <tbody>
            {askRows.map(([p, q]) => (
              <tr key={`a-${p}`}>
                <td style={{ padding: 6, color: '#f87171' }}>${(p/100).toFixed(2)}</td>
                <td style={{ padding: 6, textAlign: 'right' }}>{q}</td>
              </tr>
            ))}
          </tbody>
        </table>
      </div>
    </div>
  );
}
