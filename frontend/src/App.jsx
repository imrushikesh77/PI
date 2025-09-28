import { usePiDigits } from './hooks/usePiDigits';
import { useState, useEffect, useRef } from 'react';
import { FixedSizeList as List } from 'react-window';
import DigitRow from './components/DigitRow';
import AppHeader from './components/AppHeader';
import { ROW_HEIGHT, OVERSCAN_COUNT, DIGITS_PER_ROW_FOR_DESKTOP, DIGITS_PER_ROW_FOR_MOBILE } from './constants';

export default function App() {
  const { digits, totalDigits, digitsPerRow, handleItemsRendered } = usePiDigits();
  const [highlightedIndex, setHighlightedIndex] = useState(null);
  const [inputValue, setInputValue] = useState('');
  const listRef = useRef(null);

  useEffect(() => {
    if (highlightedIndex !== null && listRef.current) {
      const targetRow = Math.floor((highlightedIndex - 1) / digitsPerRow);
      listRef.current.scrollToItem(targetRow, 'center');
    }
  }, [highlightedIndex, digitsPerRow]);

  const handleSearch = () => {
    const index = parseInt(inputValue, 10);
    if (!isNaN(index) && index > 0 && index <= totalDigits) {
      setHighlightedIndex(index);
    } else {
      setHighlightedIndex(null);
      alert(`Please enter a valid digit index between 1 and ${totalDigits}.`);
    }
  };

  return (
    <div className="bg-gradient-to-br from-slate-950 via-indigo-950 to-purple-950 text-white min-h-screen flex flex-col overflow-hidden">

      {/* Header */}
      <AppHeader
        inputValue={inputValue}
        onInputChange={(e) => setInputValue(e.target.value)}
        onSearch={handleSearch}
        onKeyPress={(e) => e.key === 'Enter' && handleSearch()}
        totalDigits={totalDigits}
      />

      {/* Digit Viewer */}
      <main className="flex-grow overflow-hidden">
        <List
          ref={listRef}
          height={typeof window !== 'undefined' ? window.innerHeight - 80 : 600}
          itemCount={Math.ceil(totalDigits / digitsPerRow)}
          itemSize={ROW_HEIGHT}
          width="100%"
          overscanCount={OVERSCAN_COUNT}
          itemData={{ digits, highlightedIndex, digitsPerRow }}
          onItemsRendered={handleItemsRendered}
        >
          {DigitRow}
        </List>
      </main>
    </div>
  );
}
