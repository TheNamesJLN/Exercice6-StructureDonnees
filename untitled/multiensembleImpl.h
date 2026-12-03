//
//  unordered_setImpl.h
//  unordered_multiset
//
//  AUteur : Jean Goulet
//  Copyleft 2017
//
//  Modifie par : Vincent Ducharme, Automne 2022
//  Modifi par : Marie-Flavie Auclair-Fortier, Automne 2026
//
//  Devoir fait par
//     Coéquipier 1 :
//     Coéquipier 2 :

#ifndef multiensembleImpl_h
#define multiensembleImpl_h

#include <algorithm>

///////////////////////////////////////////
// avancer et reculer un iterateur

template <typename TYPE>
void multiensemble<TYPE>::iterator::avancer()
{

    // a completer

    typename list<TYPE>::iterator it=m_case._M_node.end();
    if (m_case==it) {
        typename vector<list<TYPE>*>::iterator current = m_alv._M_current.end();
        if (current==m_alv) {
            return;
        }

            m_alv++;
            m_case=m_alv._M_current.begin();


    }
    else {
        m_case++;
    }

}

template <typename TYPE>
void multiensemble<TYPE>::iterator::reculer()
{

    // a completer
    typename list<TYPE>::iterator it=m_case._M_node.begin();
    if (m_case==it) {
        typename vector<list<TYPE>*>::iterator current = m_alv._M_current.begin();
        if (current==m_alv) {
            return;
        }
        m_alv--;
        m_case=m_alv._M_current.end();
    }
    else {
        m_case--;
    }

}

/////////////////////////////////////////////////////////////////////
// fonctions generatrices

template <typename TYPE>
typename multiensemble<TYPE>::iterator
multiensemble<TYPE>::ajoute(const TYPE& val)
{
     // code a remplacer
    
    typename list<TYPE>::iterator p;
    return p;
}

template <typename TYPE>
size_t multiensemble<TYPE>::retire(const TYPE& val)
{
    // code a remplacer

    return 0;
}

template <typename TYPE>
typename multiensemble<TYPE>::iterator
multiensemble<TYPE>::supprime(typename multiensemble<TYPE>::iterator e_iter)
{
    // code a remplacer
     return e_iter;
}

#endif // !multiensembleImpl_h
