import math
import matplotlib.pyplot as plt
from math import comb

#Q1
def posterior_spam_given_positive(sensitivity, specificity, prior_spam):

    p_f_positive_given_spam = sensitivity # probability filter correctly flags spam


    p_spam = prior_spam # prior probability that an email is spam

    p_not_spam = 1 - p_spam # probability that an email is NOT spam

    p_f_positive_given_not_spam = 1 - specificity # false positive rate (1 - specificity)



    p_f_positive = (
        p_f_positive_given_spam * p_spam
        + p_f_positive_given_not_spam * p_not_spam  # Total probability of getting a positive filter result
    )


    posterior = (p_f_positive_given_spam * p_spam) / p_f_positive # Bayes theorem

    return posterior


sensitivity = 0.78   # Given values from the problem
specificity = 0.89
prior_spam = 1 / 10000  # spam is very rare

#Q2

posterior1 = posterior_spam_given_positive(
    sensitivity,
    specificity,
    prior_spam
)

# Prints
print("Posterior after one positive filter result:", posterior1)
print("As percentage:", posterior1 * 100)

#Q3
posterior2 = posterior_spam_given_positive(
    sensitivity,
    specificity,
    posterior1
)

# Print results
print("Posterior after second positive result:", posterior2)
print("As percentage:", posterior2 * 100)

#Q4

totals = [2_000_000, 7_500_000, 1_000_000_000] # Total number of emails in each scenario


for total_emails in totals: # find all the actual flagged spam emails
    expected_spam = posterior1 * total_emails

    print(f"Total emails: {total_emails:,}")
    print(f"Expected actual spam among flagged emails: {expected_spam:,.2f}")
    print()


# Part B - Questions: Probabilities
# Q1
def prob_specific_number(total_numbers=40):
    
    return 1 / total_numbers # Each number is equally likely

# Q2
def prob_two_same(total_numbers=40):
    
    return 1 / total_numbers # First employee can pick anything and second employee must match the first

# Q3
def prob_two_different(total_numbers=40):
    
    return 1 - prob_two_same(total_numbers) # Complement of picking the same number

# Q4
def prob_three_different(total_numbers=40):
    # First any number, second must avoid first ,third: must not be first two
    return 1 * (total_numbers - 1) / total_numbers * (total_numbers - 2) / total_numbers

# Q5:
def prob_all_different(m, total_numbers=40):
    
    if m > total_numbers: # If employees>>available numbers,its impossible for all picks to be different
        return 0

    probability = 1
    for i in range(m):
        probability *= (total_numbers - i) / total_numbers # Multiply conditional probabilities

    return probability


# Prints for Q1-Q5
print("Q1: Probability one employee picks a specific number =", prob_specific_number())
print("Q2: Probability 2 employees pick the same number =", prob_two_same())
print("Q3: Probability 2 employees pick different numbers =", prob_two_different())
print("Q4: Probability 3 employees pick different numbers =", prob_three_different())
print("Q5: Probability all 20 employees pick different numbers =", prob_all_different(20))


employee_counts = list(range(1, 41))
probabilities = [prob_all_different(m) for m in employee_counts]

plt.figure(figsize=(10, 6))
plt.plot(employee_counts, probabilities, marker='o')
plt.xlabel("Number of employees")
plt.ylabel("Probability all employees pick different numbers")
plt.title("Probability that all employees pick different numbers")
plt.grid(True)
plt.show()

ceo_answers = ['S', 'S', 'S', 'G', 'S', 'G', 'G', 'S', 'G', 'G', # CEO answers (as you wish....)
               'S', 'S', 'G', 'S', 'S', 'G', 'G', 'S', 'S', 'S']
# Count feedback types
n_S = ceo_answers.count('S')
n_G = ceo_answers.count('G')
n_C = ceo_answers.count('C')


#Q1(a)
def p_smaller_given_x(x, total_numbers=40):
    return (total_numbers - x) / total_numbers

def p_greater_given_x(x, total_numbers=40):
    return (x - 1) / total_numbers

def p_correct_given_x(x, total_numbers=40):
    return 1 / total_numbers


#Q1(b)
def prob_first_5_smaller(x):
    return p_smaller_given_x(x) ** 5


#Q1(c)
def prob_4_smaller_out_of_10(x):
    p_s = p_smaller_given_x(x)
    return comb(10, 4) * (p_s ** 4) * ((1 - p_s) ** 6)


#Q1(d)
def posterior_distribution(total_numbers=40):
    
    prior = {x: 1 / total_numbers for x in range(1, total_numbers + 1)}# uniform prior
    unnormalized = {}
    for x in range(1, total_numbers + 1):
        p_s = p_smaller_given_x(x)
        p_g = p_greater_given_x(x)
        p_c = p_correct_given_x(x)
        likelihood = (p_s ** n_S) * (p_g ** n_G) * (p_c ** n_C)
        unnormalized[x] = likelihood * prior[x]
    # normalize
    total = sum(unnormalized.values())
    posterior = {x: unnormalized[x] / total for x in unnormalized}
    return posterior

posterior = posterior_distribution()
print("Counts -> S:", n_S, ", G:", n_G, ", C:", n_C)
print("Posterior computed.")


# Q3
most_probable_x = max(posterior, key=posterior.get)
max_prob = posterior[most_probable_x]

print("Most probable CEO number:", most_probable_x)
print("Posterior probability:", max_prob)       


# THE WRITTEABLE ANSWERS ARE INSIDE THE .IPYNB FILE :) 