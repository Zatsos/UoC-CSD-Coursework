import numpy as np

def my_levinson(r, p):
    
    E = r[0]
    
    a = np.zeros(p)  #trexontes suntelestes
    a_old = np.zeros(p) #prohgoumenoi 

    for i in range(p):
        
        alpha = r[i+1] + np.dot(a[:i], r[i:0:-1]) # upologismos antistrofhs anadromhs
        k = -alpha / E
        a[i] = k #neos syntelesths
        if i > 0:
            a[:i] = a_old[:i] + k * np.flip(a_old[:i]) # enhmerwsh twn prohgoumenwn syntelestwn
            
        E *= (1 - k**2)
        
        a_old = np.copy(a)

    return np.concatenate(([1.0], a)) 