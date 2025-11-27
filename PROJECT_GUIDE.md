# Project Anti-Risk: A Guide for Everyone

## What is this project?
Imagine you are a wizard who wants to know if a bank is going to lose money. This computer program is like a crystal ball. It uses math to look into the future and guess how much money a bank might lose if the people it does business with run out of money.

## What is "Risk"?
Risk is just a fancy word for "the chance that something bad might happen."
If you lend your friend $5, the "risk" is that they might forget to pay you back, and you lose your $5. Banks lend *billions* of dollars, so they worry about this a lot!

## What is "Counterparty Credit Risk"?
This is a big scary phrase, but it's simple.
- **Counterparty**: The person or company you are making a deal with (like the friend you lent money to).
- **Credit Risk**: The risk that they won't have the money to pay you back when the time comes.

So, **Counterparty Credit Risk** is just worrying: "What if the person I made a bet with goes broke and can't pay me my winnings?"

## How do we predict the future? (Monte Carlo)
We can't actually see the future. But we can guess!
Imagine you want to know if it will rain tomorrow. You could look at the sky once and guess. Or, you could ask 10,000 people to look at the sky and guess. The average of all their guesses is usually better.

This program uses something called a **Monte Carlo Simulation**.
It's like rolling a dice 10,000 times to see what *might* happen to the stock market.
- In one future, the market goes up!
- In another, it goes down.
- In another, it stays the same.

By looking at thousands of these imaginary futures, we can get a good idea of what is *likely* to happen.

## What are "Options"?
This program specifically looks at "Options."
An **Option** is a special kind of deal. It gives you the *choice* (the option) to buy something later at a price we agree on today.

**Example:**
I promise to sell you a rare Pokémon card for $10 next month.
- If next month the card is worth $100, you use your option! You buy it from me for $10 and make a huge profit.
- If next month the card is worth $1, you just say "No thanks" and don't buy it. You don't lose anything (except maybe a small fee you paid for the promise).

## What is this engine doing?
1.  **Simulates the Future**: It pretends to roll dice thousands of times to create thousands of different imaginary futures for the stock market.
2.  **Prices the Bets**: For every single one of those futures, it calculates how much our "Option" bets would be worth.
3.  **Checks the Risk**: It looks at all the futures where we won money and asks: "If the other guy goes broke in this future, how much would we lose?"

It does all this math super fast (millions of calculations!) to give the bank a single number that tells them how safe they are.
