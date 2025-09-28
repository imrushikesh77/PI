/**
 * Fetches a chunk of Pi digits. This is a mock function that will be
 * replaced by a real API call to the Go backend.
 * @param {number} start - The starting index of the digit to fetch.
 * @param {number} count - The number of digits to fetch.
 * @returns {Promise<string>} A promise that resolves to a string of digits.
 */
const fetchDigits = async (start, count) => {
    console.log(`Fetching ${count} digits starting from ${start}...`);
    // In a real app, this would be:
    // const response = await fetch(`/api/digits?start=${start}&count=${count}`);
    // const data = await response.json();
    // return data.digits;

    // For now, we generate placeholder digits.
    return new Promise(resolve => {
        setTimeout(() => {
            let result = '';
            for (let i = 0; i < count; i++) {
                // This formula generates a predictable sequence for demonstration
                const digit = Math.floor(Math.sin(start + i) * 5 + 5);
                result += digit.toString();
            }
            resolve(result);
        }, 200); // Simulate network delay
    });
};

export { fetchDigits };